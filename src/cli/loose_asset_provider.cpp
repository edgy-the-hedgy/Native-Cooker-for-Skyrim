#include "loose_asset_provider.h"
#include <Windows.h>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace cooker {
namespace {
namespace fs = std::filesystem;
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


}

LooseAssetProvider::LooseAssetProvider(const fs::path& data_directory)
    : root(fs::canonical(data_directory))
{
    if (!fs::is_directory(root)) throw std::runtime_error("Data is not a directory");
}

ProfileSnapshot LooseAssetProvider::profile() const
{
    return {utf8(root), {}};
}

bool LooseAssetProvider::profile_is_current() const
{
    // The CLI cannot independently verify a complete mod-profile fingerprint.
    // Stable deployment is a caller precondition; per-file stamps are checked.
    std::error_code ec;
    return fs::is_directory(root, ec) && !ec;
}

OpenedAsset LooseAssetProvider::open(std::string_view canonical_path)
{
    OpenedAsset result;
    try {
        if (normalize_asset_path(std::string(canonical_path)) != canonical_path)
            throw std::runtime_error("noncanonical asset path");
        std::error_code ec;
        const auto logical = root / from_utf8(canonical_path);
        const bool exists = fs::exists(logical, ec);
        if (ec) throw std::runtime_error("cannot inspect effective source");
        if (!exists) {
            result.state = SourceState::unresolved;
            result.reason = "loose file absent; BSA not searched";
            return result;
        }
        const auto physical = checked_file(root, canonical_path);
        const auto size = fs::file_size(physical);
        const auto stamp = fs::last_write_time(physical);
        auto stream = std::make_unique<std::ifstream>(physical, std::ios::binary);
        if (!*stream) throw std::runtime_error("cannot open effective source");
        result.unchanged = [base = root, path = std::string(canonical_path), physical, size, stamp] {
            try {
                const auto current = checked_file(base, path);
                return current == physical && fs::file_size(current) == size &&
                    fs::last_write_time(current) == stamp;
            } catch (...) { return false; }
        };
        result.state = SourceState::ready;
        result.size = size;
        result.provenance = "effective_loose_file";
        result.bytes = std::move(stream);
    } catch (const std::exception& e) {
        result = {};
        result.state = SourceState::unreadable;
        result.reason = e.what();
    }
    return result;
}
}
