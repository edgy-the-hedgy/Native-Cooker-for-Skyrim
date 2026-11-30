#pragma once

#include <cstdint>
#include <functional>
#include <istream>
#include <memory>
#include <vector>
#include <string>
#include <string_view>

namespace cooker {

// One effective profile per inventory. A host may leave the fingerprint empty
// for diagnostic inventory only; archive publication will require a verified
// profile fingerprint and independent source revisions.
struct ProfileSnapshot {
    std::string label;
    std::string fingerprint; // Host-verified persistent revision of effective profile inputs.
    bool fingerprint_verified = false;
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

// Independent PG provenance: expected SHA-256 must come from the PG
// output, not from hashing the effective winner being verified.
struct GeneratedRoot {
    std::string path;
    std::string expected_sha256;
    std::string provenance;
};

struct GeneratedRoots {
    SourceState state = SourceState::unsupported;
    std::string revision;
    std::vector<GeneratedRoot> entries;
    std::string reason;
};

// Explicit effective variant identity; different placements can select
// different TXSTs. The host must map its shape correspondence to a NIF
// block ID, not blindly pass the engine traversal ordinal.
struct TextureOverride {
    std::uint32_t slot{};
    std::string path; // Empty means explicitly clear the authored slot.
};
struct MaterialVariant {
    std::string identity;
    std::string revision;
    std::vector<TextureOverride> textures;
};
struct MaterialOverrides {
    SourceState state = SourceState::unsupported;
    std::string revision;
    std::vector<MaterialVariant> variants;
    std::string reason;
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
    // Ready with an empty list is an authoritative empty result. Unsupported
    // is not empty coverage. Results must belong to the captured profile.
    virtual GeneratedRoots generated_roots() { return {}; }
    virtual MaterialOverrides material_overrides(std::string_view, std::string_view,
        std::uint32_t) { return {}; }
};

// Normalizes and validates a Data-relative asset path. Throws on invalid
// UTF-8, traversal, device aliases or absolute paths.
std::string normalize_asset_path(std::string value);

}
