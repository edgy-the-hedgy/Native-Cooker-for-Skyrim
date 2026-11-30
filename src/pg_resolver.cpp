#include "pg_resolver.h"
#include "source_digest.h"

#include <Windows.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <optional>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace cooker {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::json;

constexpr std::string_view diff_name = "parallaxgen_diff.json";
constexpr std::string_view dup_prefix = "meshes/_pgpatcher_dups/";

std::string utf8(const fs::path& path)
{
    const auto value = path.generic_u8string();
    return {reinterpret_cast<const char*>(value.data()), value.size()};
}

fs::path from_utf8(std::string_view value)
{
    return fs::path(std::u8string(
        reinterpret_cast<const char8_t*>(value.data()), value.size()));
}

std::string normalize_path(std::string value)
{
    std::replace(value.begin(), value.end(), '\\', '/');
    if (value.empty() || value.front() == '/' || value.back() == '/')
        throw std::runtime_error("invalid relative asset path");
    auto wide = from_utf8(value).wstring();
    if (wide.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::runtime_error("asset path too long");
    const auto count = static_cast<int>(wide.size());
    const int required = LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE,
        wide.data(), count, nullptr, 0, nullptr, nullptr, 0);
    if (required <= 0)
        throw std::runtime_error("cannot normalize asset path");
    std::wstring folded(static_cast<std::size_t>(required), L'\0');
    if (LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, wide.data(), count,
        folded.data(), required, nullptr, nullptr, 0) != required)
        throw std::runtime_error("cannot normalize asset path");

    // Reject traversal, Windows stream syntax, device aliases and trailing
    // spaces/dots, which otherwise can alias distinct logical asset paths.
    std::wstring_view rest(folded);
    while (!rest.empty()) {
        const auto slash = rest.find(L'/');
        const auto part = rest.substr(0, slash);
        if (part.empty() || part == L"." || part == L".." ||
            part.back() == L'.' || part.back() == L' ')
            throw std::runtime_error("invalid asset path component");
        for (const auto ch : part)
            if (ch < 32 || std::wstring_view(L"<>:\"|?*\\").find(ch) != std::wstring_view::npos)
                throw std::runtime_error("invalid asset path character");
        auto stem = part.substr(0, part.find(L'.'));
        while (!stem.empty() && stem.back() == L' ') stem.remove_suffix(1);
        if (stem == L"con" || stem == L"prn" || stem == L"aux" || stem == L"nul" ||
            stem == L"conin$" || stem == L"conout$" ||
            (stem.size() == 4 && (stem.starts_with(L"com") || stem.starts_with(L"lpt")) &&
                std::wstring_view(L"123456789\u00b9\u00b2\u00b3").find(stem[3]) != std::wstring_view::npos))
            throw std::runtime_error("reserved asset path component");
        if (slash == std::wstring_view::npos) break;
        rest.remove_prefix(slash + 1);
    }
    return utf8(fs::path(folded));
}

bool same_component(const fs::path& a, const fs::path& b)
{
    const auto& x = a.native();
    const auto& y = b.native();
    return CompareStringOrdinal(x.c_str(), -1, y.c_str(), -1, TRUE) == CSTR_EQUAL;
}

bool within(const fs::path& root, const fs::path& child)
{
    auto it = child.begin();
    for (const auto& part : root) {
        if (it == child.end() || !same_component(part, *it)) return false;
        ++it;
    }
    return it != child.end();
}

// Only effective loose files inside the caller's canonical Data root are
// supported. Vortex hardlinks work; external symlink/junction targets do not.
fs::path checked_file(const fs::path& root, std::string_view relative)
{
    const auto result = fs::canonical(root / from_utf8(relative));
    if (!within(root, result) || !fs::is_regular_file(result))
        throw std::runtime_error("source is not a regular file within Data");
    return result;
}

Json read_json(const fs::path& path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("cannot open manifest");
    // JSON's default last-key-wins behavior would hide ambiguous provenance.
    std::vector<std::set<std::string>> keys;
    const auto callback = [&keys](int, Json::parse_event_t event, Json& value) {
        if (event == Json::parse_event_t::object_start) keys.emplace_back();
        else if (event == Json::parse_event_t::key) {
            if (!keys.back().insert(value.get<std::string>()).second)
                throw std::runtime_error("duplicate JSON object key");
        } else if (event == Json::parse_event_t::object_end) keys.pop_back();
        return true;
    };
    return Json::parse(input, callback);
}

std::uint32_t parse_crc(const Json& value)
{
    if (!value.is_number_unsigned())
        throw std::runtime_error("expected unsigned CRC32 integer");
    const auto number = value.get<std::uint64_t>();
    if (number > std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("CRC32 outside uint32 range");
    return static_cast<std::uint32_t>(number);
}

struct Root {
    std::optional<std::uint32_t> expected;
    bool ambiguous{};
    bool generated{};
};

struct DeploymentEntry {
    std::string source;
    bool ambiguous{};
};

using Roots = std::map<std::string, Root>;
using Deployment = std::map<std::string, DeploymentEntry>;

Roots read_diff(const fs::path& root)
{
    const auto diff = read_json(checked_file(root, diff_name));
    if (!diff.is_object())
        throw std::runtime_error("unsupported PG diff schema: expected path-to-record object");
    Roots roots;
    for (const auto& [raw, entry] : diff.items()) {
        const auto path = normalize_path(raw);
        if (!entry.is_object() || !entry.contains("crc32patched"))
            throw std::runtime_error("unsupported PG diff schema: missing crc32patched");
        const auto expected = parse_crc(entry.at("crc32patched"));
        auto [it, inserted] = roots.try_emplace(path, Root{expected, false, false});
        if (!inserted) it->second.ambiguous = true;
    }
    return roots;
}

Deployment read_deployment(const fs::path& root)
{
    const auto doc = read_json(checked_file(root, "vortex.deployment.json"));
    if (!doc.is_object() || !doc.contains("files") || !doc.at("files").is_array())
        throw std::runtime_error("unsupported Vortex deployment schema");
    Deployment deployment;
    for (const auto& item : doc.at("files")) {
        if (!item.is_object() || !item.contains("relPath") || !item.at("relPath").is_string() ||
            !item.contains("source") || !item.at("source").is_string())
            throw std::runtime_error("unsupported Vortex deployment entry");
        const auto path = normalize_path(item.at("relPath").get<std::string>());
        const auto source = item.at("source").get<std::string>();
        if (source.empty())
            throw std::runtime_error("empty deployment source");
        auto [it, inserted] = deployment.try_emplace(path, DeploymentEntry{source, false});
        if (!inserted && it->second.source != source) it->second.ambiguous = true;
    }
    return deployment;
}

bool nif_path(std::string_view path)
{
    return path.starts_with("meshes/") && path.ends_with(".nif");
}

void emit(std::ostream& out, const Json& row)
{
    out << row.dump() << '\n';
    if (!out) throw std::runtime_error("cannot write root report");
}

Json inspect(const fs::path& data, const std::string& path, const Root& root,
    const Deployment& deployment)
{
    Json row{{"kind", "root"}, {"path", path},
        {"origin", root.generated ? "vortex-pg-duplicate" : "pg-diff"},
        {"status", "unresolved"}, {"geometry_class", "not_inspected"}};
    if (root.expected) row["expected_crc32"] = *root.expected;
    const auto winner = deployment.find(path);
    if (winner != deployment.end() && !winner->second.ambiguous)
        row["declared_source_package"] = winner->second.source;
    if (root.ambiguous || (winner != deployment.end() && winner->second.ambiguous)) {
        row["status"] = "ambiguous";
        return row;
    }
    if (!nif_path(path)) {
        row["status"] = "unsupported_root_type";
        return row;
    }
    try {
        std::error_code ec;
        const auto source = data / from_utf8(path);
        const auto exists = fs::exists(source, ec);
        if (ec) throw std::runtime_error("cannot inspect effective source");
        if (!exists) {
            row["status"] = "missing";
            return row;
        }
        const auto resolved = checked_file(data, path);
        const auto before_size = fs::file_size(resolved);
        const auto before_time = fs::last_write_time(resolved);
        const auto digest = digest_file(resolved);
        if (digest.bytes != before_size || fs::file_size(resolved) != before_size ||
            fs::last_write_time(resolved) != before_time) {
            row["status"] = "source_changed_during_read";
            return row;
        }
        row["actual_crc32"] = digest.crc32;
        row["source_bytes"] = digest.bytes;
        row["sha256"] = digest.sha256;
        if (!digest.bytes) row["status"] = "empty_source";
        else if (root.expected && digest.crc32 != *root.expected) row["status"] = "crc_mismatch";
        else if (root.expected) row["status"] = "crc_verified";
        else row["status"] = "deployment_linked_unverified_content";
    } catch (const std::exception&) {
        row["status"] = "source_unreadable_or_unsupported";
    }
    return row;
}
}

int resolve_pg_roots(const fs::path& data_directory, std::ostream& out)
{
    const auto data = fs::canonical(data_directory);
    if (!fs::is_directory(data)) throw std::runtime_error("Data is not a directory");
    auto roots = read_diff(data);
    Deployment deployment;
    const bool has_deployment = fs::exists(data / L"vortex.deployment.json");
    if (has_deployment) deployment = read_deployment(data);
    const auto pg = deployment.find(std::string(diff_name));
    const bool pg_link = pg != deployment.end() && !pg->second.ambiguous;
    if (pg_link) {
        for (const auto& [path, entry] : deployment) {
            if (!path.starts_with(dup_prefix) || !nif_path(path)) continue;
            if (entry.ambiguous) {
                // Do not admit ambiguous non-manifest files as PG roots.
                continue;
            }
            if (entry.source == pg->second.source)
                roots.try_emplace(path, Root{std::nullopt, false, true});
        }
    }
    emit(out, Json{{"kind", "header"}, {"report_version", 1},
        {"stage", "pg_loose_root_inventory"}, {"schema", "path-crc32patched"},
        {"data", utf8(data)}, {"vortex_manifest_present", has_deployment},
        {"generated_duplicate_provenance_available", pg_link},
        {"dependency_closure_complete", false}});

    std::map<std::string, std::uint64_t> counts;
    bool incomplete = !pg_link;
    for (const auto& [path, root] : roots) {
        const auto row = inspect(data, path, root, deployment);
        const auto status = row.at("status").get<std::string>();
        ++counts[status];
        if (status != "crc_verified" && status != "deployment_linked_unverified_content")
            incomplete = true;
        emit(out, row);
    }
    std::uint64_t ambiguous_duplicates = 0;
    for (const auto& [path, entry] : deployment)
        if (path.starts_with(dup_prefix) && nif_path(path) && entry.ambiguous)
            ++ambiguous_duplicates;
    if (ambiguous_duplicates) incomplete = true;
    emit(out, Json{{"kind", "summary"}, {"root_count", roots.size()},
        {"status_counts", counts}, {"ambiguous_duplicate_candidates", ambiguous_duplicates},
        {"supported_inventory_complete", !incomplete},
        {"dependency_closure_complete", false}, {"archive_produced", false}});
    out.flush();
    if (!out) throw std::runtime_error("cannot flush root report");
    return incomplete ? 2 : 0;
}
}
