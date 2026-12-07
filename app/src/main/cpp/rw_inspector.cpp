#include "rw_inspector.h"

namespace florida::assets {
namespace {
constexpr std::uint32_t kTexture = 0x06U;
constexpr std::uint32_t kMaterial = 0x07U;
constexpr std::uint32_t kFrameList = 0x0EU;
constexpr std::uint32_t kGeometry = 0x0FU;
constexpr std::uint32_t kClump = 0x10U;
constexpr std::uint32_t kAtomic = 0x14U;

void countChunks(const RwChunk& chunk, RwInspection& out) {
    ++out.chunkCount;
    switch (chunk.type) {
        case kClump: ++out.clumps; break;
        case kFrameList: ++out.frameLists; break;
        case kGeometry: ++out.geometries; break;
        case kAtomic: ++out.atomics; break;
        case kMaterial: ++out.materials; break;
        case kTexture: ++out.textures; break;
        default: break;
    }
    for (const auto& child : chunk.children) countChunks(child, out);
}
}

bool RwInspector::inspect(std::span<const std::byte> bytes, RwInspection& result,
                          std::string* error) const {
    result = {};
    std::vector<RwChunk> roots;
    RwChunkReader reader;
    if (!reader.parse(bytes, roots, error)) return false;
    for (const auto& root : roots) countChunks(root, result);
    result.looksLikeDff = result.clumps > 0U &&
                          result.geometries > 0U &&
                          result.frameLists > 0U;
    if (!result.looksLikeDff && error)
        *error = "RenderWare stream parsed, but expected DFF clump/frame/geometry chunks were not found";
    return result.looksLikeDff;
}

} // namespace florida::assets
