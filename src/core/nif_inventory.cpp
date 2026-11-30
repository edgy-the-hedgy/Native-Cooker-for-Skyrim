#include "nif_inventory.h"
#include "cancellation.h"

#include <nlohmann/json.hpp>

#include <bit>
#include <cmath>
#include <cstdint>
#include <istream>
#include <utility>
#include <stdexcept>
#include <string>
#include <vector>

namespace cooker {
namespace {
using Json = nlohmann::json;
constexpr std::uint32_t null_ref = 0xffffffffu;

// Defensive metadata limits, not scene/asset residency budgets. Large vertex
// payloads are skipped by seeking and never copied into the inventory.
constexpr std::uint64_t max_metadata = 64ull * 1024 * 1024;
constexpr std::uint32_t max_string = 1024 * 1024;

class Reader {
public:
    explicit Reader(std::istream& source) : input(source)
    {
        input.clear();
        input.seekg(0, std::ios::end);
        const auto end = input.tellg();
        if (end < 0) throw std::runtime_error("cannot size NIF");
        size = static_cast<std::uint64_t>(static_cast<std::streamoff>(end));
        seek(0, size);
    }

    void seek(std::uint64_t start, std::uint64_t end)
    {
        if (start > end || end > size) throw std::runtime_error("invalid NIF range");
        input.clear();
        input.seekg(static_cast<std::streamoff>(start));
        if (!input) throw std::runtime_error("cannot seek NIF");
        pos = start;
        limit = end;
    }
    std::uint64_t remaining() const { return limit - pos; }
    std::uint64_t position() const { return pos; }
    std::uint64_t file_size() const { return size; }

    std::uint8_t u8() { return static_cast<std::uint8_t>(number(1)); }
    std::uint16_t u16() { return static_cast<std::uint16_t>(number(2)); }
    std::uint32_t u32() { return static_cast<std::uint32_t>(number(4)); }
    std::uint64_t u64() { return number(8); }
    float f32()
    {
        const auto f = std::bit_cast<float>(u32());
        if (!std::isfinite(f)) throw std::runtime_error("nonfinite NIF parameter");
        return f;
    }
    Json floats(unsigned count)
    {
        Json result = Json::array();
        for (unsigned i = 0; i < count; ++i) result.push_back(f32());
        return result;
    }
    std::string string(std::uint32_t count)
    {
        if (count > max_string || count > remaining())
            throw std::runtime_error("invalid NIF string length");
        std::string result(count, '\0');
        read(result.data(), count);
        return result;
    }
    std::string sized_string() { return string(u32()); }
    void skip(std::uint64_t count)
    {
        if (count > remaining()) throw std::runtime_error("truncated NIF data");
        seek(pos + count, limit);
    }

private:
    void read(char* destination, std::size_t count)
    {
        if (count > remaining()) throw std::runtime_error("truncated NIF data");
        if (count && !input.read(destination, static_cast<std::streamsize>(count)))
            throw std::runtime_error("cannot read NIF data");
        pos += count;
    }
    std::uint64_t number(unsigned count)
    {
        unsigned char bytes[8]{};
        read(reinterpret_cast<char*>(bytes), count);
        std::uint64_t result{};
        for (unsigned i = 0; i < count; ++i)
            result |= static_cast<std::uint64_t>(bytes[i]) << (8 * i);
        return result;
    }

    std::istream& input;
    std::uint64_t size{}, pos{}, limit{};
};

struct Block {
    std::uint16_t type{};
    std::uint64_t offset{};
    std::uint32_t size{};
};

struct Index {
    std::vector<std::string> types;
    std::vector<std::string> strings;
    std::vector<Block> blocks;
};

void check_count(Reader& r, std::uint64_t count, std::uint64_t minimum)
{
    if (count > r.remaining() / minimum || count > max_metadata / minimum)
        throw std::runtime_error("invalid or excessive NIF metadata count");
}

Index read_index(Reader& r)
{
    std::string header;
    for (unsigned i = 0; i < 128; ++i) {
        const auto ch = r.u8();
        if (ch == '\n') break;
        header += static_cast<char>(ch);
    }
    if (header != "Gamebryo File Format, Version 20.2.0.7" ||
        r.u32() != 0x14020007u || r.u8() != 1 || r.u32() != 12)
        throw std::runtime_error("unsupported NIF version or endianness");
    const auto count = r.u32();
    if (r.u32() != 100)
        throw std::runtime_error("unsupported Bethesda stream (requires SSE 100)");

    // SSE export header has three byte-length-prefixed strings.
    for (int i = 0; i < 3; ++i) r.skip(r.u8());

    Index index;
    const auto type_count = r.u16();
    check_count(r, type_count, 4);
    for (unsigned i = 0; i < type_count; ++i) index.types.push_back(r.sized_string());
    check_count(r, count, 6);
    if (count > max_metadata / sizeof(Block))
        throw std::runtime_error("excessive NIF block directory");
    index.blocks.resize(count);
    for (auto& b : index.blocks) {
        b.type = r.u16();
        if (b.type >= index.types.size()) throw std::runtime_error("invalid block type");
    }
    for (auto& b : index.blocks) b.size = r.u32();

    const auto string_count = r.u32();
    const auto declared_max = r.u32();
    check_count(r, string_count, 4);
    if (string_count > max_metadata / sizeof(std::string))
        throw std::runtime_error("excessive NIF string table");
    for (std::uint32_t i = 0; i < string_count; ++i) {
        auto value = r.sized_string();
        if (value.size() > declared_max || r.position() > max_metadata)
            throw std::runtime_error("invalid or excessive NIF string table");
        index.strings.push_back(std::move(value));
    }
    const auto group_count = r.u32();
    check_count(r, group_count, 4);
    r.skip(static_cast<std::uint64_t>(group_count) * 4);
    if (r.position() > max_metadata) throw std::runtime_error("excessive NIF header");

    auto offset = r.position();
    for (auto& b : index.blocks) {
        if (b.size > r.file_size() - offset) throw std::runtime_error("truncated NIF block");
        b.offset = offset;
        offset += b.size;
    }
    r.seek(offset, r.file_size());
    const auto root_count = r.u32();
    check_count(r, root_count, 4);
    for (std::uint32_t i = 0; i < root_count; ++i)
        if (r.u32() >= count) throw std::runtime_error("invalid NIF footer root");
    if (r.remaining()) throw std::runtime_error("unexpected trailing NIF data");
    return index;
}

const std::string& block_type(const Index& index, std::uint32_t id)
{
    if (id >= index.blocks.size()) throw std::runtime_error("invalid NIF block reference");
    return index.types[index.blocks[id].type];
}
void open_block(Reader& r, const Index& index, std::uint32_t id)
{
    if (id >= index.blocks.size()) throw std::runtime_error("invalid NIF block reference");
    const auto& b = index.blocks[id];
    r.seek(b.offset, b.offset + b.size);
}

struct ObjectInfo {
    std::string name;
    std::uint32_t controller{};
};

ObjectInfo object_net(Reader& r, const Index& index)
{
    ObjectInfo result;
    const auto name = r.u32();
    if (name != null_ref) {
        if (name >= index.strings.size()) throw std::runtime_error("invalid NIF string reference");
        result.name = index.strings[name];
    }
    const auto extra_count = r.u32();
    check_count(r, extra_count, 4);
    for (std::uint32_t i = 0; i < extra_count; ++i) {
        const auto ref = r.u32();
        if (ref != null_ref && ref >= index.blocks.size())
            throw std::runtime_error("invalid NIF extra-data reference");
    }
    result.controller = r.u32();
    if (result.controller != null_ref && result.controller >= index.blocks.size())
        throw std::runtime_error("invalid NIF controller reference");
    return result;
}

Json texture_slots(Reader& r, const Index& index, std::uint32_t id)
{
    if (block_type(index, id) != "BSShaderTextureSet")
        throw std::runtime_error("unexpected texture-set block type");
    open_block(r, index, id);
    const auto count = r.u32();
    check_count(r, count, 4);
    if (count > 256) throw std::runtime_error("unsupported texture-slot count");
    Json slots = Json::array();
    for (std::uint32_t i = 0; i < count; ++i)
        slots.push_back(Json{{"slot", i}, {"authored_path", r.sized_string()}});
    if (r.remaining()) throw std::runtime_error("unexpected texture-set payload");
    return slots;
}

Json lighting(Reader& r, const Index& index, std::uint32_t id)
{
    open_block(r, index, id);
    const auto type = r.u32();
    const auto object = object_net(r, index);
    const auto flags1 = r.u32();
    const auto flags2 = r.u32();
    const auto uv_offset = r.floats(2);
    const auto uv_scale = r.floats(2);
    const auto texture_set = r.u32();
    const auto emissive = r.floats(3);
    const auto emissive_scale = r.f32();
    const auto clamp = r.u32();
    const auto alpha = r.f32();
    const auto refraction = r.f32();
    const auto gloss = r.f32();
    const auto specular = r.floats(3);
    const auto strength = r.f32();
    const auto lighting_effect1 = r.f32();
    const auto lighting_effect2 = r.f32();

    Json result{{"block", id}, {"shader_type", type}, {"name", object.name},
        {"controller", object.controller}, {"flags1", flags1}, {"flags2", flags2},
        {"uv_offset", uv_offset}, {"uv_scale", uv_scale},
        {"texture_set_block", texture_set}, {"emissive_color", emissive},
        {"emissive_scale", emissive_scale}, {"clamp_mode", clamp}, {"alpha", alpha},
        {"refraction_strength", refraction}, {"glossiness", gloss},
        {"specular_color", specular}, {"specular_strength", strength},
        {"lighting_effect1", lighting_effect1}, {"lighting_effect2", lighting_effect2},
        {"unparsed_shader_tail_bytes", r.remaining()}};
    if (texture_set != null_ref) result["texture_slots"] = texture_slots(r, index, texture_set);
    else result["texture_slots"] = Json::array();
    return result;
}

Json shape(Reader& r, const Index& index, std::uint32_t id)
{
    open_block(r, index, id);
    const auto object = object_net(r, index);
    const auto flags = r.u32();
    const auto translation = r.floats(3);
    const auto rotation = r.floats(9);
    const auto scale = r.f32();
    const auto collision = r.u32();
    const auto sphere = r.floats(4);
    const auto skin = r.u32();
    const auto shader = r.u32();
    const auto alpha = r.u32();
    const auto vertex_desc = r.u64();
    const auto triangles = r.u16();
    const auto vertices = r.u16();
    const auto data_size = r.u32();
    if (data_size > r.remaining()) throw std::runtime_error("truncated NIF shape data");
    for (const auto ref : {collision, skin, shader, alpha})
        if (ref != null_ref && ref >= index.blocks.size())
            throw std::runtime_error("invalid shape reference");

    Json result{{"block", id}, {"block_type", block_type(index, id)}, {"name", object.name},
        {"status", "metadata_only"}, {"static_eligibility", "not_certified"},
        {"controller", object.controller}, {"av_flags", flags},
        {"local_translation", translation}, {"local_rotation", rotation}, {"local_scale", scale},
        {"local_bounding_sphere", sphere}, {"collision_block", collision},
        {"skin_block", skin}, {"shader_block", shader}, {"alpha_block", alpha},
        {"vertex_descriptor", vertex_desc}, {"vertex_count", vertices},
        {"triangle_count", triangles}, {"vertex_index_payload_bytes", data_size}};
    if (skin != null_ref || object.controller != null_ref)
        result["status"] = "unsupported_deformation_or_controller";
    if (alpha != null_ref) {
        if (block_type(index, alpha) != "NiAlphaProperty")
            throw std::runtime_error("unexpected alpha property type");
        open_block(r, index, alpha);
        const auto property = object_net(r, index);
        result["alpha_property"] = Json{{"flags", r.u16()}, {"threshold", r.u8()},
            {"controller", property.controller}};
    }
    if (shader == null_ref || block_type(index, shader) != "BSLightingShaderProperty") {
        if (result["status"] == "metadata_only") result["status"] = "unsupported_shader";
    } else {
        result["lighting"] = lighting(r, index, shader);
        if (result["lighting"]["controller"] != null_ref)
            result["status"] = "unsupported_deformation_or_controller";
        if (result["lighting"]["texture_set_block"] == null_ref && result["status"] == "metadata_only")
            result["status"] = "missing_texture_set";
    }
    return result;
}

bool shape_type(const std::string& type)
{
    return type.find("TriShape") != std::string::npos ||
        type == "NiTriStrips" || type == "NiMesh" || type == "BSGeometry";
}
}

Json inspect_nif(std::istream& source, std::stop_token stop)
{
    Reader reader(source);
    const auto index = read_index(reader);
    Json shapes = Json::array();
    std::uint64_t unsupported = 0;
    for (std::uint32_t id = 0; id < index.blocks.size(); ++id) {
        check_cancel(stop);
        const auto& type = block_type(index, id);
        if (!shape_type(type)) continue;
        if (type != "BSTriShape" && type != "BSSubIndexTriShape") {
            ++unsupported;
            shapes.push_back(Json{{"block", id}, {"block_type", type},
                {"status", "unsupported_shape_type"}});
            continue;
        }
        try {
            auto row = shape(reader, index, id);
            if (row["status"] != "metadata_only") ++unsupported;
            shapes.push_back(std::move(row));
        } catch (const std::exception& e) {
            ++unsupported;
            shapes.push_back(Json{{"block", id}, {"block_type", type},
                {"status", "invalid_or_unsupported_shape"}, {"reason", e.what()}});
        }
    }
    return Json{{"status", "metadata_inventory_only"}, {"stream_version", 100},
        {"block_count", index.blocks.size()}, {"unsupported_shape_count", unsupported},
        {"shape_count", shapes.size()}, {"shapes", std::move(shapes)},
        {"static_eligibility_certified", false}, {"dependency_closure_complete", false}};
}
}
