#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>
#include <stop_token>

namespace cooker {
struct SourceDigest {
    std::uint64_t bytes{};
    std::uint32_t crc32{};
    std::string sha256;
};

// Read the source once with bounded working memory.
SourceDigest digest_stream(std::istream& input, std::stop_token stop = {});
SourceDigest digest_stream_range(std::istream& input, std::uint64_t offset,
    std::uint64_t length, std::stop_token stop = {});
}
