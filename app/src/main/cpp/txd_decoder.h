#pragma once

#include "rw_chunk_reader.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace florida::assets {

enum class TextureCompression : std::uint8_t { Unknown, Dxt1, Dxt3, Dxt5 };

struct TxdTexture {
    std::string name;
    std::string maskName;
    std::uint32_t platformId = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t depth = 0;
    std::uint32_t mipLevels = 0;
    std::uint32_t rasterFormat = 0;
    TextureCompression compression = TextureCompression::Unknown;
    std::vector<std::byte> rgba; // Top mip only; empty for unsupported raster layouts.
};

struct TxdDecodeReport {
    std::size_t textureCount = 0;
    std::size_t decodedTopMips = 0;
    std::vector<std::string> warnings;
};

class TxdDecoder {
public:
    bool decode(std::span<const std::byte> bytes, std::vector<TxdTexture>& textures,
                TxdDecodeReport& report, std::string* error = nullptr) const;
};

} // namespace florida::assets
