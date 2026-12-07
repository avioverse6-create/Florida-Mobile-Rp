#include "dff_decoder.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

namespace florida::assets {
namespace {
constexpr std::uint32_t kStruct = 0x01U;
constexpr std::uint32_t kFrameList = 0x0EU;
constexpr std::uint32_t kGeometry = 0x0FU;
constexpr std::uint32_t kClump = 0x10U;
constexpr std::uint32_t kAtomic = 0x14U;
constexpr std::uint32_t kMaterialList = 0x08U;
constexpr std::uint32_t kMaterial = 0x07U;
constexpr std::uint32_t kTexture = 0x06U;
constexpr std::uint32_t kMaxFrames = 8192U;
constexpr std::uint32_t kMaxVertices = 2'000'000U;
constexpr std::uint32_t kMaxTriangles = 4'000'000U;

std::uint32_t u32(const std::byte* p) {
    return std::to_integer<std::uint32_t>(p[0]) |
        (std::to_integer<std::uint32_t>(p[1]) << 8U) |
        (std::to_integer<std::uint32_t>(p[2]) << 16U) |
        (std::to_integer<std::uint32_t>(p[3]) << 24U);
}
std::string fixedString(const std::byte* p, std::size_t size) {
    std::size_t length = 0;
    while (length < size && p[length] != std::byte{0}) ++length;
    return std::string(reinterpret_cast<const char*>(p), length);
}
std::uint16_t u16(const std::byte* p) {
    return static_cast<std::uint16_t>(std::to_integer<unsigned>(p[0]) |
        (std::to_integer<unsigned>(p[1]) << 8U));
}
float f32(const std::byte* p) {
    const std::uint32_t bits = u32(p);
    float value = 0.0F;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}
bool finiteRange(const std::byte* p, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i)
        if (!std::isfinite(f32(p + i * 4U))) return false;
    return true;
}
const RwChunk* firstChild(const RwChunk& parent, std::uint32_t type) {
    for (const auto& child : parent.children)
        if (child.type == type) return &child;
    return nullptr;
}
bool payloadFits(const RwChunk& chunk, std::size_t bytes, std::size_t need) {
    return need <= bytes && chunk.payloadSize >= need &&
        chunk.payloadOffset <= bytes && chunk.payloadSize <= bytes - chunk.payloadOffset;
}

bool decodeFrameList(const RwChunk& chunk, std::span<const std::byte> bytes,
                     std::vector<DffFrame>& out, std::string* error) {
    const auto* st = firstChild(chunk, kStruct);
    if (!st || !payloadFits(*st, bytes.size(), 4U)) {
        if (error) *error = "DFF frame list has no valid STRUCT";
        return false;
    }
    const auto* p = bytes.data() + st->payloadOffset;
    const auto count = u32(p);
    if (count > kMaxFrames || static_cast<std::uint64_t>(count) * 56U > st->payloadSize - 4U) {
        if (error) *error = "DFF frame count or frame payload is out of bounds";
        return false;
    }
    out.reserve(out.size() + count);
    p += 4U;
    for (std::uint32_t i = 0; i < count; ++i, p += 56U) {
        if (!finiteRange(p, 12U)) {
            if (error) *error = "DFF frame contains a non-finite transform";
            return false;
        }
        DffFrame frame;
        for (std::size_t j = 0; j < 9U; ++j) frame.basis[j] = f32(p + j * 4U);
        for (std::size_t j = 0; j < 3U; ++j) frame.position[j] = f32(p + (9U + j) * 4U);
        frame.parent = static_cast<std::int32_t>(u32(p + 48U));
        frame.flags = u32(p + 52U);
        out.push_back(frame);
    }
    return true;
}

bool decodeMaterial(const RwChunk& chunk, std::span<const std::byte> bytes,
                   DffMaterial& out) {
    const auto* st = firstChild(chunk, kStruct);
    if (!st || !payloadFits(*st, bytes.size(), 28U)) return false;
    const auto* p = bytes.data() + st->payloadOffset;
    for (std::size_t i = 0; i < 4U; ++i)
        out.color[i] = static_cast<std::uint8_t>(std::to_integer<unsigned>(p[4U + i]));
    out.textured = u32(p + 12U) != 0U;
    if (!out.textured) return true;
    for (const auto& child : chunk.children) {
        if (child.type != kTexture) continue;
        const auto* textureStruct = firstChild(child, kStruct);
        if (!textureStruct || !payloadFits(*textureStruct, bytes.size(), 68U)) continue;
        const auto* tp = bytes.data() + textureStruct->payloadOffset;
        out.textureName = fixedString(tp + 4U, 32U);
        out.maskName = fixedString(tp + 36U, 32U);
        break;
    }
    return true;
}

bool decodeMaterialList(const RwChunk& chunk, std::span<const std::byte> bytes,
                        DffGeometry& geometry) {
    const auto* st = firstChild(chunk, kStruct);
    if (!st || !payloadFits(*st, bytes.size(), 4U)) return false;
    const auto* p = bytes.data() + st->payloadOffset;
    const std::uint32_t count = u32(p);
    if (count > 65536U || static_cast<std::uint64_t>(count) * 4U > st->payloadSize - 4U)
        return false;
    geometry.materialCount = count;
    std::vector<std::int32_t> references;
    references.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i)
        references.push_back(static_cast<std::int32_t>(u32(p + 4U + i * 4U)));

    std::vector<DffMaterial> newMaterials;
    for (const auto& child : chunk.children) {
        if (child.type != kMaterial) continue;
        DffMaterial material;
        if (!decodeMaterial(child, bytes, material)) return false;
        newMaterials.push_back(std::move(material));
    }
    geometry.materials.reserve(count);
    std::size_t nextNew = 0;
    for (const auto reference : references) {
        if (reference < 0) {
            if (nextNew >= newMaterials.size()) return false;
            geometry.materials.push_back(newMaterials[nextNew++]);
        } else {
            const auto index = static_cast<std::size_t>(reference);
            if (index >= geometry.materials.size()) return false;
            geometry.materials.push_back(geometry.materials[index]);
        }
    }
    return true;
}

bool decodeGeometry(const RwChunk& chunk, std::span<const std::byte> bytes,
                    DffGeometry& out, std::string* error) {
    const auto* st = firstChild(chunk, kStruct);
    if (!st || !payloadFits(*st, bytes.size(), 16U)) {
        if (error) *error = "DFF geometry has no valid STRUCT";
        return false;
    }
    const auto* p = bytes.data() + st->payloadOffset;
    const auto flags = u32(p);
    const auto triangleCount = u32(p + 4U);
    const auto vertexCount = u32(p + 8U);
    const auto morphCount = u32(p + 12U);
    if (vertexCount > kMaxVertices || triangleCount > kMaxTriangles ||
        morphCount == 0U || morphCount > 64U) {
        if (error) *error = "DFF geometry counts exceed decoder limits";
        return false;
    }
    std::size_t cursor = 16U;
    const bool prelight = (flags & 0x08U) != 0U;
    const std::uint32_t uvSets = (flags & 0x80U) != 0U
        ? 2U : ((flags & 0x04U) != 0U ? 1U : 0U);
    const std::uint64_t uvBytes = static_cast<std::uint64_t>(uvSets) * vertexCount * 8U;
    const std::uint64_t prelightBytes = prelight ? static_cast<std::uint64_t>(vertexCount) * 4U : 0U;
    const std::uint64_t triangleBytes = static_cast<std::uint64_t>(triangleCount) * 8U;
    const std::uint64_t baseBytes = 16U + prelightBytes + uvBytes + triangleBytes;
    if (baseBytes > st->payloadSize) {
        if (error) *error = "DFF geometry arrays exceed STRUCT bounds";
        return false;
    }
    cursor += static_cast<std::size_t>(prelightBytes + uvBytes);
    out.flags = flags;
    out.vertices.resize(vertexCount);
    if (uvSets > 0U) {
        std::size_t uvCursor = 16U + static_cast<std::size_t>(prelightBytes);
        for (std::uint32_t v = 0; v < vertexCount; ++v) {
            const auto* uv = p + uvCursor + static_cast<std::size_t>(v) * 8U;
            if (!finiteRange(uv, 2U)) {
                if (error) *error = "DFF texture coordinates contain non-finite values";
                return false;
            }
            out.vertices[v].uv = {f32(uv), f32(uv + 4U)};
            out.vertices[v].hasUv = true;
        }
    }
    out.triangles.reserve(triangleCount);
    for (std::uint32_t i = 0; i < triangleCount; ++i, cursor += 8U) {
        const auto* t = p + cursor;
        out.triangles.push_back({u16(t), u16(t + 2U), u16(t + 4U), u16(t + 6U)});
    }
    bool gotPositions = false;
    bool gotNormals = false;
    for (std::uint32_t morph = 0; morph < morphCount; ++morph) {
        if (cursor > st->payloadSize || st->payloadSize - cursor < 24U) {
            if (error) *error = "DFF morph target header is truncated";
            return false;
        }
        const auto* mt = p + cursor;
        cursor += 24U; // bounding sphere and presence flags
        const bool hasPositions = u32(mt + 16U) != 0U;
        const bool hasNormals = u32(mt + 20U) != 0U;
        const std::uint64_t needed = (hasPositions ? static_cast<std::uint64_t>(vertexCount) * 12U : 0U) +
                                     (hasNormals ? static_cast<std::uint64_t>(vertexCount) * 12U : 0U);
        if (needed > st->payloadSize - cursor) {
            if (error) *error = "DFF morph target vertex arrays are truncated";
            return false;
        }
        if (morph == 0U && hasPositions) {
            if (!finiteRange(p + cursor, static_cast<std::size_t>(vertexCount) * 3U)) {
                if (error) *error = "DFF vertex positions contain non-finite values";
                return false;
            }
            for (std::uint32_t v = 0; v < vertexCount; ++v)
                for (std::size_t axis = 0; axis < 3U; ++axis)
                    out.vertices[v].position[axis] = f32(p + cursor + (v * 3U + axis) * 4U);
            gotPositions = true;
        }
        if (hasPositions) cursor += static_cast<std::size_t>(vertexCount) * 12U;
        if (morph == 0U && hasNormals) {
            if (!finiteRange(p + cursor, static_cast<std::size_t>(vertexCount) * 3U)) {
                if (error) *error = "DFF vertex normals contain non-finite values";
                return false;
            }
            for (std::uint32_t v = 0; v < vertexCount; ++v) {
                for (std::size_t axis = 0; axis < 3U; ++axis)
                    out.vertices[v].normal[axis] = f32(p + cursor + (v * 3U + axis) * 4U);
                out.vertices[v].hasNormal = true;
            }
            gotNormals = true;
        }
        if (hasNormals) cursor += static_cast<std::size_t>(vertexCount) * 12U;
    }
    if (!gotPositions) {
        if (error) *error = "DFF geometry has no position array in its first morph target";
        return false;
    }
    if (!gotNormals) for (auto& vertex : out.vertices) vertex.hasNormal = false;
    for (const auto& triangle : out.triangles) {
        if (triangle.v1 >= vertexCount || triangle.v2 >= vertexCount || triangle.v3 >= vertexCount) {
            if (error) *error = "DFF triangle references a vertex outside the geometry";
            return false;
        }
    }
    for (const auto& child : chunk.children) {
        if (child.type != kMaterialList) continue;
        if (!decodeMaterialList(child, bytes, out)) {
            if (error) *error = "DFF material list is malformed or references unavailable materials";
            return false;
        }
    }
    return true;
}

bool decodeAtomic(const RwChunk& chunk, std::span<const std::byte> bytes, DffAtomic& out) {
    const auto* st = firstChild(chunk, kStruct);
    if (!st || !payloadFits(*st, bytes.size(), 16U)) return false;
    const auto* p = bytes.data() + st->payloadOffset;
    out.frameIndex = static_cast<std::int32_t>(u32(p));
    out.geometryIndex = static_cast<std::int32_t>(u32(p + 4U));
    out.flags = u32(p + 8U);
    return true;
}
}

bool DffDecoder::decode(std::span<const std::byte> bytes,
                        std::vector<DffFrame>& frames,
                        std::vector<DffGeometry>& geometries,
                        std::vector<DffAtomic>& atomics,
                        DffDecodeReport& report,
                        std::string* error) const {
    frames.clear(); geometries.clear(); atomics.clear(); report = {};
    std::vector<RwChunk> roots;
    RwChunkReader reader;
    if (!reader.parse(bytes, roots, error)) return false;
    bool foundClump = false;
    for (const auto& root : roots) {
        if (root.type != kClump) continue;
        foundClump = true;
        for (const auto& child : root.children) {
            if (child.type == kFrameList) {
                if (!decodeFrameList(child, bytes, frames, error)) return false;
            } else if (child.type == kGeometry) {
                DffGeometry geometry;
                if (!decodeGeometry(child, bytes, geometry, error)) return false;
                geometries.push_back(std::move(geometry));
            } else if (child.type == kAtomic) {
                DffAtomic atomic;
                if (decodeAtomic(child, bytes, atomic)) atomics.push_back(atomic);
                else report.warnings.emplace_back("Skipped atomic with malformed STRUCT");
            }
        }
    }
    if (!foundClump || frames.empty() || geometries.empty()) {
        if (error) *error = "DFF requires a clump containing frames and geometry";
        return false;
    }
    for (const auto& atomic : atomics) {
        if (atomic.frameIndex < 0 || static_cast<std::size_t>(atomic.frameIndex) >= frames.size() ||
            atomic.geometryIndex < 0 || static_cast<std::size_t>(atomic.geometryIndex) >= geometries.size())
            report.warnings.emplace_back("Atomic references an unavailable frame or geometry");
    }
    report.frames = frames.size();
    report.geometries = geometries.size();
    report.triangles = 0;
    for (const auto& geometry : geometries) report.triangles += geometry.triangles.size();
    report.atomics = atomics.size();
    return true;
}

} // namespace florida::assets
