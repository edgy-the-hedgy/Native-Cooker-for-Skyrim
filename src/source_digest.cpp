#include "source_digest.h"

#include <Windows.h>
#include <bcrypt.h>

#include <array>
#include <algorithm>
#include <fstream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace cooker {
namespace {
void check(NTSTATUS status, const char* operation)
{
    if (status < 0)
        throw std::runtime_error(operation);
}

struct Algorithm {
    BCRYPT_ALG_HANDLE value{};
    ~Algorithm() { if (value) BCryptCloseAlgorithmProvider(value, 0); }
};
struct Hash {
    BCRYPT_HASH_HANDLE value{};
    ~Hash() { if (value) BCryptDestroyHash(value); }
};

constexpr auto crc_table()
{
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t i = 0; i < table.size(); ++i) {
        auto c = i;
        for (int bit = 0; bit < 8; ++bit)
            c = (c >> 1) ^ ((c & 1u) ? 0xedb88320u : 0u);
        table[i] = c;
    }
    return table;
}
constexpr auto crc = crc_table();
}

namespace {
SourceDigest digest(const std::filesystem::path& path, std::uint64_t offset,
    std::optional<std::uint64_t> length)
{
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("cannot open source");

    if (offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
        throw std::runtime_error("source offset overflow");
    input.seekg(static_cast<std::streamoff>(offset));
    if (!input) throw std::runtime_error("cannot seek source");

    Algorithm algorithm;
    check(BCryptOpenAlgorithmProvider(&algorithm.value, BCRYPT_SHA256_ALGORITHM,
        nullptr, 0), "cannot open SHA-256 provider");
    DWORD object_size{}, hash_size{}, written{};
    check(BCryptGetProperty(algorithm.value, BCRYPT_OBJECT_LENGTH,
        reinterpret_cast<PUCHAR>(&object_size), sizeof(object_size), &written, 0),
        "cannot query SHA-256 object size");
    check(BCryptGetProperty(algorithm.value, BCRYPT_HASH_LENGTH,
        reinterpret_cast<PUCHAR>(&hash_size), sizeof(hash_size), &written, 0),
        "cannot query SHA-256 digest size");
    if (hash_size != 32 || !object_size)
        throw std::runtime_error("unexpected SHA-256 provider properties");
    std::vector<unsigned char> object(object_size);
    Hash hash;
    check(BCryptCreateHash(algorithm.value, &hash.value, object.data(),
        object_size, nullptr, 0, 0), "cannot create SHA-256 hash");

    std::array<unsigned char, 64 * 1024> buffer{};
    SourceDigest result;
    std::uint32_t checksum = 0xffffffffu;
    for (;;) {
        const auto request = length ? std::min<std::uint64_t>(buffer.size(), *length - result.bytes) : buffer.size();
        if (!request) break;
        input.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(request));
        const auto count = input.gcount();
        if (count > 0) {
            const auto size = static_cast<std::uint64_t>(count);
            if (size > std::numeric_limits<std::uint64_t>::max() - result.bytes)
                throw std::runtime_error("source size overflow");
            result.bytes += size;
            check(BCryptHashData(hash.value, buffer.data(),
                static_cast<ULONG>(count), 0), "cannot hash source bytes");
            for (std::streamsize i = 0; i < count; ++i)
                checksum = crc[(checksum ^ buffer[static_cast<std::size_t>(i)]) & 0xffu]
                    ^ (checksum >> 8);
        }
        if (input.bad() || (input.fail() && !input.eof()))
            throw std::runtime_error("cannot read source");
        if (input.eof())
            break;
    }
    if (length && result.bytes != *length)
        throw std::runtime_error("truncated source range");
    std::array<unsigned char, 32> digest{};
    check(BCryptFinishHash(hash.value, digest.data(),
        static_cast<ULONG>(digest.size()), 0), "cannot finish SHA-256 hash");
    constexpr char hex[] = "0123456789abcdef";
    result.sha256.reserve(digest.size() * 2);
    for (const auto byte : digest) {
        result.sha256 += hex[byte >> 4];
        result.sha256 += hex[byte & 15u];
    }
    result.crc32 = checksum ^ 0xffffffffu;
    return result;
}
}

SourceDigest digest_file(const std::filesystem::path& path)
{
    return digest(path, 0, std::nullopt);
}
SourceDigest digest_file_range(const std::filesystem::path& path, std::uint64_t offset,
    std::uint64_t length)
{
    return digest(path, offset, length);
}
}
