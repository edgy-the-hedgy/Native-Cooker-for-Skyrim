#include "dds_inventory.h"
#include "cancellation.h"
#include "source_digest.h"

#include <dxgiformat.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <istream>
#include <utility>
#include <limits>
#include <stdexcept>
#include <string>

namespace cooker {
namespace {
using Json = nlohmann::json;
using U64 = std::uint64_t;
using U32 = std::uint32_t;

constexpr U32 fourcc(char a, char b, char c, char d)
{
    return static_cast<U32>(a) | (static_cast<U32>(b) << 8) |
        (static_cast<U32>(c) << 16) | (static_cast<U32>(d) << 24);
}

struct Format {
    DXGI_FORMAT dxgi;
    U32 unit_bytes;
    bool block;
};

Format describe(DXGI_FORMAT format)
{
    switch (format) {
    case DXGI_FORMAT_BC1_UNORM:
    case DXGI_FORMAT_BC1_UNORM_SRGB:
    case DXGI_FORMAT_BC4_UNORM:
    case DXGI_FORMAT_BC4_SNORM:
        return {format, 8, true};
    case DXGI_FORMAT_BC2_UNORM:
    case DXGI_FORMAT_BC2_UNORM_SRGB:
    case DXGI_FORMAT_BC3_UNORM:
    case DXGI_FORMAT_BC3_UNORM_SRGB:
    case DXGI_FORMAT_BC5_UNORM:
    case DXGI_FORMAT_BC5_SNORM:
    case DXGI_FORMAT_BC6H_UF16:
    case DXGI_FORMAT_BC6H_SF16:
    case DXGI_FORMAT_BC7_UNORM:
    case DXGI_FORMAT_BC7_UNORM_SRGB:
        return {format, 16, true};
    case DXGI_FORMAT_R8_UNORM:
    case DXGI_FORMAT_R8_SNORM:
    case DXGI_FORMAT_A8_UNORM:
        return {format, 1, false};
    case DXGI_FORMAT_R8G8_UNORM:
    case DXGI_FORMAT_R8G8_SNORM:
    case DXGI_FORMAT_R16_UNORM:
    case DXGI_FORMAT_R16_FLOAT:
    case DXGI_FORMAT_B5G6R5_UNORM:
    case DXGI_FORMAT_B5G5R5A1_UNORM:
        return {format, 2, false};
    case DXGI_FORMAT_R8G8B8A8_UNORM:
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
    case DXGI_FORMAT_B8G8R8A8_UNORM:
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
    case DXGI_FORMAT_B8G8R8X8_UNORM:
    case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB:
    case DXGI_FORMAT_R16G16_FLOAT:
    case DXGI_FORMAT_R16G16_UNORM:
    case DXGI_FORMAT_R32_FLOAT:
    case DXGI_FORMAT_R10G10B10A2_UNORM:
    case DXGI_FORMAT_R11G11B10_FLOAT:
        return {format, 4, false};
    case DXGI_FORMAT_R16G16B16A16_FLOAT:
    case DXGI_FORMAT_R16G16B16A16_UNORM:
    case DXGI_FORMAT_R32G32_FLOAT:
        return {format, 8, false};
    case DXGI_FORMAT_R32G32B32A32_FLOAT:
        return {format, 16, false};
    default:
        throw std::runtime_error("unsupported DDS DXGI format");
    }
}

struct Reader {
    std::istream& file;
    U64 size{};
    explicit Reader(std::istream& source) : file(source)
    {
        file.clear();
        file.seekg(0, std::ios::end);
        const auto end = file.tellg();
        if (end < 0) throw std::runtime_error("cannot size DDS");
        size = static_cast<U64>(static_cast<std::streamoff>(end));
        file.seekg(0);
    }
    U32 word()
    {
        std::array<unsigned char, 4> b{};
        if (!file.read(reinterpret_cast<char*>(b.data()), 4))
            throw std::runtime_error("truncated DDS header");
        return U32(b[0]) | (U32(b[1]) << 8) | (U32(b[2]) << 16) | (U32(b[3]) << 24);
    }
};

struct PixelFormat {
    U32 flags{}, code{}, bits{}, r{}, g{}, b{}, a{};
};

DXGI_FORMAT legacy_format(const PixelFormat& p, U32& alpha)
{
    constexpr U32 alpha_pixels = 1, alpha_only = 2, code = 4, rgb = 0x40,
        luminance = 0x20000;
    if (p.flags & code) {
        switch (p.code) {
        case fourcc('D','X','T','1'): return DXGI_FORMAT_BC1_UNORM;
        case fourcc('D','X','T','2'): alpha = 2; return DXGI_FORMAT_BC2_UNORM;
        case fourcc('D','X','T','3'): return DXGI_FORMAT_BC2_UNORM;
        case fourcc('D','X','T','4'): alpha = 2; return DXGI_FORMAT_BC3_UNORM;
        case fourcc('D','X','T','5'): return DXGI_FORMAT_BC3_UNORM;
        case fourcc('A','T','I','1'):
        case fourcc('B','C','4','U'): return DXGI_FORMAT_BC4_UNORM;
        case fourcc('B','C','4','S'): return DXGI_FORMAT_BC4_SNORM;
        case fourcc('A','T','I','2'):
        case fourcc('B','C','5','U'): return DXGI_FORMAT_BC5_UNORM;
        case fourcc('B','C','5','S'): return DXGI_FORMAT_BC5_SNORM;
        default: throw std::runtime_error("unsupported legacy DDS FourCC");
        }
    }
    // Accept exact native layouts only. Do not silently convert RGB24,
    // luminance-alpha swizzles, or legacy numeric D3DFORMAT values.
    if (p.flags == (rgb | alpha_pixels) && p.bits == 32 && p.a == 0xff000000u) {
        if (p.r == 0xff && p.g == 0xff00 && p.b == 0xff0000)
            return DXGI_FORMAT_R8G8B8A8_UNORM;
        if (p.r == 0xff0000 && p.g == 0xff00 && p.b == 0xff)
            return DXGI_FORMAT_B8G8R8A8_UNORM;
    }
    if (p.flags == rgb && p.bits == 32 && !p.a &&
        p.r == 0xff0000 && p.g == 0xff00 && p.b == 0xff) {
        alpha = 3;
        return DXGI_FORMAT_B8G8R8X8_UNORM;
    }
    if (p.flags == rgb && p.bits == 16 && !p.a &&
        p.r == 0xf800 && p.g == 0x07e0 && p.b == 0x001f)
        return DXGI_FORMAT_B5G6R5_UNORM;
    if (p.flags == (rgb | alpha_pixels) && p.bits == 16 &&
        p.r == 0x7c00 && p.g == 0x03e0 && p.b == 0x001f && p.a == 0x8000)
        return DXGI_FORMAT_B5G5R5A1_UNORM;
    if (p.flags == luminance && p.bits == 8 && p.r == 0xff && !p.g && !p.b && !p.a)
        throw std::runtime_error("legacy luminance requires explicit view/swizzle semantics");
    if (p.flags == alpha_only && p.bits == 8 && p.a == 0xff && !p.r && !p.g && !p.b)
        return DXGI_FORMAT_A8_UNORM;
    throw std::runtime_error("unsupported legacy DDS pixel layout");
}

U64 add(U64 a, U64 b)
{
    if (b > std::numeric_limits<U64>::max() - a) throw std::runtime_error("DDS size overflow");
    return a + b;
}
U64 multiply(U64 a, U64 b)
{
    if (b && a > std::numeric_limits<U64>::max() / b) throw std::runtime_error("DDS size overflow");
    return a * b;
}
U64 align(U64 n, U64 boundary)
{
    return add(n, boundary - 1) & ~(boundary - 1);
}
}

Json inspect_dds(std::istream& source, std::stop_token stop)
{
    Reader reader(source);
    if (reader.word() != fourcc('D','D','S',' ') || reader.word() != 124)
        throw std::runtime_error("invalid DDS magic or header size");
    const auto flags = reader.word();
    const auto height = reader.word();
    const auto width = reader.word();
    const auto pitch = reader.word();
    const auto depth = reader.word();
    const auto declared_mips = reader.word();
    for (int i = 0; i < 11; ++i) reader.word();
    if (reader.word() != 32) throw std::runtime_error("invalid DDS pixel format size");
    const PixelFormat pixel{reader.word(), reader.word(), reader.word(),
        reader.word(), reader.word(), reader.word(), reader.word()};
    const auto caps = reader.word();
    const auto caps2 = reader.word();
    reader.word(); reader.word(); reader.word();

    // D3D12 baseline 2D resource limits, not arbitrary residency caps.
    if ((flags & 0x1007u) != 0x1007u || !(caps & 0x1000u) ||
        !width || !height || width > 16384 || height > 16384 ||
        depth > 1 || (flags & 0x800000u) || (caps2 & 0x200000u))
        throw std::runtime_error("invalid or unsupported DDS 2D resource");
    const bool mip_flag = (flags & 0x20000u) != 0;
    if ((mip_flag && !declared_mips) || (!mip_flag && declared_mips > 1))
        throw std::runtime_error("inconsistent DDS mip count");
    const auto mips = mip_flag ? declared_mips : 1u;
    U32 max_mips = 1;
    for (auto dim = std::max(width, height); dim > 1; dim >>= 1) ++max_mips;
    if (mips > max_mips) throw std::runtime_error("excessive DDS mip count");

    U32 slices = 1, alpha_mode = 0;
    bool cube = false;
    U64 payload_offset = 128;
    DXGI_FORMAT dxgi{};
    if ((pixel.flags & 4u) && pixel.code == fourcc('D','X','1','0')) {
        dxgi = static_cast<DXGI_FORMAT>(reader.word());
        const auto dimension = reader.word();
        const auto misc = reader.word();
        const auto array = reader.word();
        const auto misc2 = reader.word();
        payload_offset = 148;
        if (dimension != 3 || !array || (misc & ~4u) || (misc2 & ~7u) || misc2 > 4)
            throw std::runtime_error("unsupported DDS DX10 resource flags");
        cube = (misc & 4u) != 0;
        if (array > (cube ? 2048u / 6u : 2048u))
            throw std::runtime_error("DDS array exceeds 2D resource limit");
        slices = array * (cube ? 6u : 1u);
        alpha_mode = misc2;
        if (!cube && (caps2 & 0xfe00u))
            throw std::runtime_error("inconsistent DDS cube flags");
        if (cube && (caps2 & 0xfe00u) && (caps2 & 0xfe00u) != 0xfe00u)
            throw std::runtime_error("partial legacy cube flags on DX10 cube");
    } else {
        dxgi = legacy_format(pixel, alpha_mode);
        cube = (caps2 & 0x200u) != 0;
        if (cube) {
            if ((caps2 & 0xfc00u) != 0xfc00u)
                throw std::runtime_error("partial legacy DDS cubemap");
            slices = 6;
        } else if (caps2 & 0xfc00u) throw std::runtime_error("orphan DDS cube faces");
    }
    if (cube && width != height) throw std::runtime_error("nonsquare DDS cubemap");

    const auto format = describe(dxgi);
    Json subresources = Json::array();
    U64 source_offset = payload_offset;
    U64 upload_end = 0;
    for (U32 slice = 0; slice < slices; ++slice) {
        for (U32 mip = 0; mip < mips; ++mip) {
            check_cancel(stop);
            const auto w = std::max(1u, width >> mip);
            const auto h = std::max(1u, height >> mip);
            const U64 columns = format.block ? (U64(w) + 3) / 4 : w;
            const U64 rows = format.block ? (U64(h) + 3) / 4 : h;
            const U64 row_bytes = multiply(columns, format.unit_bytes);
            const U64 bytes = multiply(row_bytes, rows);
            if (!slice && !mip) {
                if ((flags & 8u) && pitch != row_bytes)
                    throw std::runtime_error("unsupported padded or inconsistent DDS pitch");
                if ((flags & 0x80000u) && pitch != bytes)
                    throw std::runtime_error("inconsistent DDS linear size");
            }
            const U64 end = add(source_offset, bytes);
            if (end > reader.size) throw std::runtime_error("truncated DDS subresource");
            const U64 upload_offset = align(upload_end, 512);
            const U64 upload_pitch = align(row_bytes, 256);
            // Conservative padded row storage, not exact device allocation.
            upload_end = add(upload_offset, multiply(upload_pitch, rows));
            subresources.push_back(Json{{"slice", slice}, {"mip", mip},
                {"subresource", U64(slice) * mips + mip}, {"width", w}, {"height", h},
                {"source_offset", source_offset}, {"source_bytes", bytes},
                {"row_bytes", row_bytes}, {"rows", rows},
                {"upload_offset_estimate", upload_offset}, {"upload_row_pitch_estimate", upload_pitch}});
            source_offset = end;
        }
    }
    if (source_offset != reader.size)
        throw std::runtime_error("unexpected trailing DDS bytes or unsupported row padding");
    const auto payload_bytes = source_offset - payload_offset;
    const auto digest = digest_stream_range(source, payload_offset, payload_bytes, stop);

    // Deliberately conservative: format/alpha/cube interpretations are part
    // of identity. No cross-format view aliasing or material semantic merging.
    const auto key = std::string("dds-v1:") + std::to_string(static_cast<U32>(dxgi)) +
        ":" + std::to_string(width) + ":" + std::to_string(height) +
        ":" + std::to_string(slices) + ":" + std::to_string(mips) +
        ":" + std::to_string(cube) + ":" + std::to_string(alpha_mode) + ":" + digest.sha256;
    return Json{{"status", "validated_tight_2d_layout"}, {"dxgi_format", static_cast<U32>(dxgi)},
        {"width", width}, {"height", height}, {"array_slices", slices}, {"mip_levels", mips},
        {"cubemap", cube}, {"alpha_mode", alpha_mode}, {"block_compressed", format.block},
        {"payload_offset", payload_offset}, {"payload_bytes", payload_bytes},
        {"payload_sha256", digest.sha256}, {"canonical_candidate_key", key},
        {"padded_upload_bytes_estimate", upload_end}, {"subresources", std::move(subresources)}};
}
}
