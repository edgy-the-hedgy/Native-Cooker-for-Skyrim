#pragma once

#include <cstdint>
#include <functional>
#include <istream>
#include <memory>
#include <string>
#include <string_view>

namespace cooker {

// One effective profile per inventory. A host may leave the fingerprint empty
// for diagnostic inventory only; archive publication will require a verified
// profile fingerprint and independent source revisions.
struct ProfileSnapshot {
    std::string label;
    std::string fingerprint;
};

enum class SourceState { ready, missing, unresolved, ambiguous, unsupported, unreadable };

struct OpenedAsset {
    SourceState state = SourceState::unresolved;
    std::unique_ptr<std::istream> bytes;
    std::uint64_t size = 0;
    std::string provenance;
    std::string reason;
    // Must remain callable while the stream is alive. True means the captured
    // source revision is still current, not merely that the stream is open.
    std::function<bool()> unchanged;
};

class IAssetProvider {
public:
    virtual ~IAssetProvider() = default;
    virtual ProfileSnapshot profile() const = 0;
    // Paths are canonical UTF-8, Data-relative, slash separated. A ready
    // result supplies a seekable binary stream of exactly size bytes and a
    // revision check. No engine object/pointer crosses this boundary.
    // Calls are synchronous and serialized by the current inventory pass.
    virtual OpenedAsset open(std::string_view canonical_path) = 0;
    virtual bool profile_is_current() const = 0;
};

// Normalizes and validates a Data-relative asset path. Throws on invalid
// UTF-8, traversal, device aliases or absolute paths.
std::string normalize_asset_path(std::string value);

}
