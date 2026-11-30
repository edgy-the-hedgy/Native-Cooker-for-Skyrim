#include <NativeCooker/Inventory.h>
#include "source_digest.h"
#include "cancellation.h"
#include "nif_inventory.h"
#include "dds_inventory.h"

#include <Windows.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <utility>
#include <cstdint>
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
using Json = nlohmann::json;

constexpr std::string_view diff_name = "parallaxgen_diff.json";
constexpr std::string_view dup_prefix = "meshes/_pgpatcher_dups/";

const char* state_name(SourceState state)
{
    switch (state) {
    case SourceState::ready: return "ready";
    case SourceState::missing: return "missing";
    case SourceState::unresolved: return "unresolved";
    case SourceState::ambiguous: return "ambiguous";
    case SourceState::unsupported: return "unsupported";
    case SourceState::unreadable: return "unreadable";
    }
    return "unresolved";
}

std::istream& ready_stream(OpenedAsset& source)
{
    if (source.state != SourceState::ready || !source.bytes || !source.unchanged ||
        !source.unchanged())
        throw std::runtime_error("source not ready or revision unavailable");
    source.bytes->clear();
    source.bytes->seekg(0);
    if (!*source.bytes) throw std::runtime_error("source is not seekable");
    return *source.bytes;
}

void add_source_status(Json& row, const OpenedAsset& source)
{
    row["source_state"] = state_name(source.state);
    if (!source.provenance.empty()) row["source_provenance"] = source.provenance;
    if (!source.reason.empty()) row["reason"] = source.reason;
}

Json read_json(OpenedAsset& source)
{
    auto& input = ready_stream(source);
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
    auto result = Json::parse(input, callback);
    if (!source.unchanged()) throw std::runtime_error("manifest revision changed");
    return result;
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
    std::string expected_sha256;
    std::string pg_provenance;
};

struct DeploymentEntry {
    std::string source;
    bool ambiguous{};
};

using Roots = std::map<std::string, Root>;
using Deployment = std::map<std::string, DeploymentEntry>;

Roots read_diff(IAssetProvider& provider)
{
    auto source = provider.open(diff_name);
    const auto diff = read_json(source);
    if (!diff.is_object())
        throw std::runtime_error("unsupported PG diff schema: expected path-to-record object");
    Roots roots;
    for (const auto& [raw, entry] : diff.items()) {
        const auto path = normalize_asset_path(raw);
        if (!entry.is_object() || !entry.contains("crc32patched"))
            throw std::runtime_error("unsupported PG diff schema: missing crc32patched");
        const auto expected = parse_crc(entry.at("crc32patched"));
        auto [it, inserted] = roots.try_emplace(path, Root{expected, false, false});
        if (!inserted) it->second.ambiguous = true;
    }
    return roots;
}

Deployment read_deployment(OpenedAsset& source)
{
    const auto doc = read_json(source);
    if (!doc.is_object() || !doc.contains("files") || !doc.at("files").is_array())
        throw std::runtime_error("unsupported Vortex deployment schema");
    Deployment deployment;
    for (const auto& item : doc.at("files")) {
        if (!item.is_object() || !item.contains("relPath") || !item.at("relPath").is_string() ||
            !item.contains("source") || !item.at("source").is_string())
            throw std::runtime_error("unsupported Vortex deployment entry");
        const auto path = normalize_asset_path(item.at("relPath").get<std::string>());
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
    out << row.dump(-1, ' ', false, Json::error_handler_t::replace) << '\n';
    if (!out) throw std::runtime_error("cannot write root report");
}

Json inspect(IAssetProvider& data, const std::string& path, const Root& root,
    const Deployment& deployment, std::stop_token stop)
{
    Json row{{"kind", "root"}, {"path", path},
        {"origin", root.generated ? (root.expected_sha256.empty() ? "vortex-pg-duplicate" : "host-pg-generated") : "pg-diff"},
        {"status", "unresolved"}, {"geometry_class", "not_inspected"}};
    if (root.expected) row["expected_crc32"] = *root.expected;
    if (!root.expected_sha256.empty()) row["expected_sha256"] = root.expected_sha256;
    if (!root.pg_provenance.empty()) row["pg_provenance"] = root.pg_provenance;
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
        auto source = data.open(path);
        add_source_status(row, source);
        if (source.state != SourceState::ready) {
            row["status"] = state_name(source.state);
            return row;
        }
        const auto digest = digest_stream(ready_stream(source), stop);
        if (digest.bytes != source.size || !source.unchanged()) {
            row["status"] = "source_changed_during_read";
            return row;
        }
        row["actual_crc32"] = digest.crc32;
        row["source_bytes"] = digest.bytes;
        row["sha256"] = digest.sha256;
        if (!digest.bytes) row["status"] = "empty_source";
        else if (root.expected && digest.crc32 != *root.expected) row["status"] = "crc_mismatch";
        else if (!root.expected_sha256.empty() && digest.sha256 != root.expected_sha256)
            row["status"] = "pg_generated_sha_mismatch";
        else if (!root.expected_sha256.empty()) row["status"] = "pg_generated_sha_verified";
        else if (root.expected) row["status"] = "crc_verified";
        else row["status"] = "deployment_linked_unverified_content";
    } catch (const std::exception&) {
        row["status"] = "source_unreadable_or_unsupported";
    }
    return row;
}
using Dependencies = std::map<std::string, Json>;

std::string texture_path(const std::string& raw)
{
    if (raw.empty() || raw.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw.data(),
            static_cast<int>(raw.size()), nullptr, 0))
        throw std::runtime_error("invalid texture path encoding");
    auto path = normalize_asset_path(raw);
    if (!path.starts_with("textures/") || !path.ends_with(".dds"))
        throw std::runtime_error("unsupported texture path (requires textures/...dds)");
    return path;
}

Json inspect_dependency(IAssetProvider& data, const std::string& path,
    const Deployment& deployment, std::stop_token stop)
{
    Json result{{"kind", "texture_dependency"}, {"path", path}};
    const auto source = deployment.find(path);
    if (source != deployment.end()) {
        if (source->second.ambiguous) {
            result["status"] = "ambiguous";
            return result;
        }
        result["declared_source_package"] = source->second.source;
    }
    try {
        auto asset = data.open(path);
        add_source_status(result, asset);
        if (asset.state != SourceState::ready) {
            result["status"] = state_name(asset.state);
            return result;
        }
        auto& stream = ready_stream(asset);
        const auto digest = digest_stream(stream, stop);
        if (digest.bytes != asset.size || !asset.unchanged()) {
            result["status"] = "source_changed_during_read";
            return result;
        }
        result["status"] = digest.bytes ? "source_hashed" : "empty_source";
        result["sha256"] = digest.sha256;
        result["source_bytes"] = digest.bytes;
        if (digest.bytes) {
            try {
                auto dds = inspect_dds(stream, stop);
                const auto after = digest_stream(stream, stop);
                if (after.sha256 != digest.sha256 || after.bytes != digest.bytes ||
                    !asset.unchanged())
                    throw std::runtime_error("DDS source changed during inspection");
                result["dds"] = std::move(dds);
                result["status"] = "dds_validated";
            } catch (const std::exception& e) {
                result["status"] = "dds_invalid_or_unsupported";
                result["reason"] = e.what();
            }
        }
    } catch (const std::exception& e) {
        result["status"] = "source_unreadable_or_unsupported";
        result["reason"] = e.what();
    }
    return result;
}

void inspect_root_shapes(IAssetProvider& data, Json& root, const Deployment& deployment,
    Dependencies& dependencies, bool& incomplete, std::stop_token stop)
{
    // Generated candidates without independent expected content are not yet
    // admitted as verified shape sources.
    if (root["status"] != "crc_verified" && root["status"] != "pg_generated_sha_verified") {
        root["nif_inventory"] = Json{{"status", "not_admitted_unverified_root"}};
        incomplete = true;
        return;
    }
    try {
        const auto path = root.at("path").get<std::string>();
        auto asset = data.open(path);
        auto& source = ready_stream(asset);
        const auto before = digest_stream(source, stop);
        if (before.sha256 != root.at("sha256").get<std::string>() || before.bytes != asset.size)
            throw std::runtime_error("NIF revision changed before inspection");
        auto inventory = inspect_nif(source, stop);
        // Verify the parser read a stable source revision before publishing
        // shape-to-dependency edges. Caller must keep the profile unchanged.
        const auto after = digest_stream(source, stop);
        if (after.sha256 != root.at("sha256").get<std::string>() ||
            after.bytes != root.at("source_bytes").get<std::uint64_t>() || !asset.unchanged())
            throw std::runtime_error("NIF source changed between hashing and inspection");

        if (inventory.at("unsupported_shape_count").get<std::uint64_t>() ||
            inventory.at("shape_count").get<std::uint64_t>() == 0)
            incomplete = true;
        auto resolve_slot = [&](Json& slot) {
            check_cancel(stop);
            const auto raw = slot.at("authored_path").get<std::string>();
            if (raw.empty()) {
                slot["status"] = "empty_authored_slot";
                return;
            }
            try {
                const auto key = texture_path(raw);
                auto it = dependencies.find(key);
                if (it == dependencies.end())
                    it = dependencies.emplace(key, inspect_dependency(data, key, deployment, stop)).first;
                slot["dependency_path"] = key;
                slot["status"] = it->second.at("status");
                if (slot["status"] != "dds_validated") incomplete = true;
            } catch (const std::exception& e) {
                slot["status"] = "invalid_or_unsupported_texture_path";
                slot["reason"] = e.what();
                incomplete = true;
            }
        };
        for (auto& shape : inventory.at("shapes")) {
            check_cancel(stop);
            if (!shape.contains("lighting")) continue;
            auto& authored = shape["lighting"]["texture_slots"];
            for (auto& slot : authored) resolve_slot(slot);
            auto overrides = data.material_overrides(path, before.sha256,
                shape.at("block").get<std::uint32_t>());
            shape["override_state"] = state_name(overrides.state);
            shape["override_revision"] = overrides.revision;
            if (!overrides.reason.empty()) shape["override_reason"] = overrides.reason;
            if (overrides.state != SourceState::ready || overrides.revision.empty()) {
                incomplete = true;
                continue;
            }
            std::sort(overrides.variants.begin(), overrides.variants.end(),
                [](const auto& a, const auto& b) { return a.identity < b.identity; });
            std::set<std::string> identities;
            Json variants = Json::array();
            for (auto& variant : overrides.variants) {
                check_cancel(stop);
                if (variant.identity.empty() || variant.revision.empty() ||
                    !identities.insert(variant.identity).second) {
                    shape["override_state"] = "invalid_variant_identity";
                    incomplete = true;
                    continue;
                }
                std::sort(variant.textures.begin(), variant.textures.end(),
                    [](const auto& a, const auto& b) { return a.slot < b.slot; });
                std::set<std::uint32_t> slots;
                Json changes = Json::array();
                bool valid = true;
                for (const auto& change : variant.textures) {
                    if (!slots.insert(change.slot).second ||
                        change.slot >= authored.size()) {
                        valid = false;
                        break;
                    }
                }
                if (!valid) {
                    shape["override_state"] = "invalid_variant_slots";
                    incomplete = true;
                    continue;
                }
                for (const auto& change : variant.textures) {
                    Json slot{{"slot", change.slot}, {"authored_path", change.path}};
                    resolve_slot(slot);
                    changes.push_back(std::move(slot));
                }
                variants.push_back(Json{{"identity", variant.identity},
                    {"revision", variant.revision}, {"texture_overrides", std::move(changes)}});
            }
            shape["material_variants"] = std::move(variants);
        }
        root["geometry_class"] = "metadata_only_not_certified_static";
        root["nif_inventory"] = std::move(inventory);
    } catch (const std::exception& e) {
        root["nif_inventory"] = Json{{"status", "invalid_or_unsupported_nif"},
            {"reason", e.what()}};
        incomplete = true;
    }
}

}

int resolve_pg_roots(IAssetProvider& data, std::ostream& out, const InventoryOptions& options)
{
    const auto stop = options.stop;
    const bool inspect_shapes = options.inspect_shapes;
    const auto progress = [&](InventoryStage stage, std::uint64_t completed, std::uint64_t total) {
        check_cancel(stop);
        if (options.progress) options.progress({stage, completed, total});
        check_cancel(stop);
    };
    try {
    progress(InventoryStage::discovering, 0, 0);
    const auto profile = data.profile();
    if (!data.profile_is_current()) throw std::runtime_error("profile snapshot is stale");
    auto roots = read_diff(data);
    Deployment deployment;
    auto deployment_source = data.open("vortex.deployment.json");
    const bool has_deployment = deployment_source.state == SourceState::ready;
    if (has_deployment) deployment = read_deployment(deployment_source);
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
    auto generated = data.generated_roots();
    const bool generated_authoritative = generated.state == SourceState::ready && !generated.revision.empty();
    bool generated_invalid = generated.state == SourceState::ready && !generated_authoritative;
    const auto is_sha256 = [](std::string_view value) {
        return value.size() == 64 && std::all_of(value.begin(), value.end(), [](char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        });
    };
    if (generated_authoritative) {
        for (const auto& entry : generated.entries) {
            check_cancel(stop);
            try {
                const auto path = normalize_asset_path(entry.path);
                if (!path.starts_with(dup_prefix) || !nif_path(path) ||
                    !is_sha256(entry.expected_sha256) || entry.provenance.empty()) {
                    generated_invalid = true;
                    continue;
                }
                auto [it, inserted] = roots.try_emplace(path, Root{std::nullopt, false, true});
                auto& root = it->second;
                if (!root.expected_sha256.empty() &&
                    (root.expected_sha256 != entry.expected_sha256 ||
                        root.pg_provenance != entry.provenance))
                    root.ambiguous = true;
                else {
                    root.expected_sha256 = entry.expected_sha256;
                    root.pg_provenance = entry.provenance;
                }
            } catch (const std::exception&) { generated_invalid = true; }
        }
    }
    emit(out, Json{{"kind", "header"}, {"report_version", 3},
        {"stage", inspect_shapes ? "pg_nif_metadata_inventory" : "pg_root_inventory"}, {"schema", "path-crc32patched"},
        {"profile_label", profile.label}, {"profile_fingerprint", profile.fingerprint},
        {"vortex_manifest_present", has_deployment}, {"vortex_manifest_state", state_name(deployment_source.state)},
        {"generated_duplicate_provenance_available", pg_link || generated_authoritative},
        {"host_generated_roots_state", state_name(generated.state)},
        {"host_generated_roots_revision", generated.revision},
        {"host_generated_roots_reason", generated.reason},
        {"profile_fingerprint_verified", profile.fingerprint_verified && !profile.fingerprint.empty()},
        {"dependency_closure_complete", false}});

    std::map<std::string, std::uint64_t> counts;
    bool incomplete = (!pg_link && !generated_authoritative) || generated_invalid;
    bool inspection_incomplete = false;
    Dependencies dependencies;
    std::uint64_t completed_roots = 0;
    for (const auto& [path, root] : roots) {
        progress(InventoryStage::inspecting_roots, completed_roots, roots.size());
        auto row = inspect(data, path, root, deployment, stop);
        const auto status = row.at("status").get<std::string>();
        ++counts[status];
        if (status != "crc_verified" && status != "pg_generated_sha_verified" && status != "deployment_linked_unverified_content")
            incomplete = true;
        if (inspect_shapes) inspect_root_shapes(data, row, deployment, dependencies, inspection_incomplete, stop);
        emit(out, row);
        ++completed_roots;
    }
    progress(InventoryStage::inspecting_roots, completed_roots, roots.size());
    std::map<std::string, std::string> canonical_candidates;
    std::uint64_t validated_textures = 0, candidate_aliases = 0;
    std::uint64_t total_payload = 0, unique_payload = 0;
    const auto accumulate = [](std::uint64_t& target, std::uint64_t value) {
        if (value > std::numeric_limits<std::uint64_t>::max() - target)
            throw std::runtime_error("texture inventory byte count overflow");
        target += value;
    };
    std::uint64_t completed_dependencies = 0;
    for (auto& [path, row] : dependencies) {
        progress(InventoryStage::emitting_dependencies, completed_dependencies, dependencies.size());
        if (row["status"] == "dds_validated") {
            const auto& dds = row.at("dds");
            const auto key = dds.at("canonical_candidate_key").get<std::string>();
            const auto bytes = dds.at("payload_bytes").get<std::uint64_t>();
            const auto [it, inserted] = canonical_candidates.try_emplace(key, path);
            row["canonical_candidate_path"] = it->second;
            ++validated_textures;
            accumulate(total_payload, bytes);
            if (inserted) accumulate(unique_payload, bytes);
            else ++candidate_aliases;
        }
        emit(out, row);
        ++completed_dependencies;
    }
    progress(InventoryStage::emitting_dependencies, completed_dependencies, dependencies.size());
    std::uint64_t ambiguous_duplicates = 0;
    for (const auto& [path, entry] : deployment)
        if (path.starts_with(dup_prefix) && nif_path(path) && entry.ambiguous)
            ++ambiguous_duplicates;
    if (ambiguous_duplicates) incomplete = true;
    const auto current = data.profile();
    const bool profile_current = data.profile_is_current() && current.label == profile.label &&
        current.fingerprint == profile.fingerprint && current.fingerprint_verified == profile.fingerprint_verified;
    if (!profile_current) incomplete = true;
    progress(InventoryStage::finished, completed_roots, roots.size());
    emit(out, Json{{"kind", "summary"}, {"root_count", roots.size()},
        {"cancelled", false}, {"host_generated_evidence_invalid", generated_invalid},
        {"status_counts", counts}, {"ambiguous_duplicate_candidates", ambiguous_duplicates},
        {"supported_inventory_complete", !incomplete}, {"profile_snapshot_current", profile_current},
        {"shape_metadata_requested", inspect_shapes},
        {"supported_shape_inspection_complete", inspect_shapes && !incomplete && !inspection_incomplete},
        {"unique_texture_dependencies", dependencies.size()},
        {"validated_dds_count", validated_textures},
        {"canonical_texture_candidates", canonical_candidates.size()},
        {"candidate_texture_aliases", candidate_aliases},
        {"validated_texture_payload_bytes", total_payload},
        {"candidate_unique_payload_bytes", unique_payload},
        {"candidate_duplicate_payload_bytes", total_payload - unique_payload},
        {"dependency_closure_complete", false}, {"archive_produced", false}});
    out.flush();
    if (!out) throw std::runtime_error("cannot flush root report");
    return incomplete || inspection_incomplete ? 2 : 0;
    } catch (const InventoryCancelled&) {
        emit(out, Json{{"kind", "summary"}, {"cancelled", true},
            {"supported_inventory_complete", false}, {"supported_shape_inspection_complete", false},
            {"dependency_closure_complete", false}, {"archive_produced", false}});
        out.flush();
        if (!out) throw std::runtime_error("cannot flush cancelled report");
        return 3;
    }
}
}
