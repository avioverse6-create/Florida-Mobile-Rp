#pragma once

#include "dff_decoder.h"
#include "txd_decoder.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace florida::assets {

struct ResolvedMaterial {
    std::array<float, 3> tint{1.0F,1.0F,1.0F};
    std::int32_t textureIndex = -1;
    std::int32_t maskTextureIndex = -1;
    bool textured = false;
};

struct MaterialResolveReport {
    std::size_t materialCount = 0;
    std::size_t textureMatches = 0;
    std::size_t maskMatches = 0;
    std::size_t missingTextures = 0;
    std::vector<std::string> warnings;
};

// Resolves RenderWare material texture and mask names against one decoded TXD.
// Name matching is ASCII case-insensitive and ignores a trailing file extension.
class MaterialResolver {
public:
    bool resolve(const DffGeometry& geometry,
                 const std::vector<TxdTexture>& dictionary,
                 std::vector<ResolvedMaterial>& output,
                 MaterialResolveReport& report,
                 std::string* error = nullptr) const;
};

} // namespace florida::assets
