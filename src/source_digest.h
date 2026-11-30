#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace cooker {
struct SourceDigest {
    std::uint64_t bytes{};
    std::uint32_t crc32{};
    std::string sha256;
};

// Read the source once with bounded working memory.
SourceDigest digest_file(const std::filesystem::path& path);
}
