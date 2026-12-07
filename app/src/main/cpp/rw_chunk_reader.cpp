#include "rw_chunk_reader.h"

#include <limits>

namespace florida::assets {
namespace {
constexpr std::size_t kHeaderSize = 12U;
constexpr unsigned kMaxDepth = 32U;
constexpr std::uint32_t kStruct = 0x01U;
constexpr std::uint32_t kString = 0x02U;
constexpr std::uint32_t kExtension = 0x03U;
constexpr std::uint32_t kTexture = 0x06U;
constexpr std::uint32_t kMaterial = 0x07U;
constexpr std::uint32_t kMaterialList = 0x08U;
constexpr std::uint32_t kAtomicSection = 0x09U;
constexpr std::uint32_t kPlaneSection = 0x0AU;
constexpr std::uint32_t kWorld = 0x0BU;
constexpr std::uint32_t kFrameList = 0x0EU;
constexpr std::uint32_t kGeometry = 0x0FU;
constexpr std::uint32_t kClump = 0x10U;
constexpr std::uint32_t kAtomic = 0x14U;
constexpr std::uint32_t kGeometryList = 0x1AU;
constexpr std::uint32_t kNativeTexture = 0x15U;\nconstexpr std::uint32_t kTextureDictionary = 0x16U;

std::uint32_t readU32(const std::byte* p) {
    return static_cast<std::uint32_t>(std::to_integer<unsigned char>(p[0]))
         | (static_cast<std::uint32_t>(std::to_integer<unsigned char>(p[1])) << 8U)
         | (static_cast<std::uint32_t>(std::to_integer<unsigned char>(p[2])) << 16U)
         | (static_cast<std::uint32_t>(std::to_integer<unsigned char>(p[3])) << 24U);
}

bool isContainer(std::uint32_t id) {
    switch (id) {
        case kTexture: case kMaterial: case kMaterialList: case kAtomicSection:
        case kPlaneSection: case kWorld: case kFrameList: case kGeometry:
        case kClump: case kAtomic: case kGeometryList: case kNativeTexture:
        case kTextureDictionary:
            return true;
        default: return false;
    }
}
}

bool RwChunkReader::parse(std::span<const std::byte> bytes,
                          std::vector<RwChunk>& roots, std::string* error) const {
    roots.clear();
    if (bytes.empty()) {
        if (error) *error = "RenderWare stream is empty";
        return false;
    }
    return parseRange(bytes, 0U, bytes.size(), 0U, roots, error);
}

bool RwChunkReader::parseRange(std::span<const std::byte> bytes, std::size_t begin,
                               std::size_t end, unsigned depth,
                               std::vector<RwChunk>& out, std::string* error) const {
    auto fail = [&](const char* message) {
        if (error) *error = message;
        return false;
    };
    if (depth > kMaxDepth) return fail("RenderWare chunk nesting limit exceeded");
    std::size_t cursor = begin;
    while (cursor < end) {
        if (end - cursor < kHeaderSize) return fail("Truncated RenderWare chunk header");
        const auto* header = bytes.data() + cursor;
        const std::uint32_t type = readU32(header);
        const std::uint32_t length = readU32(header + 4U);
        const std::uint32_t version = readU32(header + 8U);
        const std::size_t payload = cursor + kHeaderSize;
        if (length > end - payload) return fail("RenderWare chunk payload exceeds parent bounds");

        RwChunk chunk{type, version, cursor, payload, length, {}};
        if (isContainer(type) && length >= kHeaderSize) {
            if (!parseRange(bytes, payload, payload + length, depth + 1U,
                            chunk.children, error)) return false;
        }
        out.push_back(std::move(chunk));
        cursor = payload + length;
    }
    return cursor == end;
}

} // namespace florida::assets
