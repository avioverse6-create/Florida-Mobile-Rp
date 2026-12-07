#pragma once

#include "rw_chunk_reader.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace florida::assets {

struct DffFrame {
    std::array<float, 9> basis{};
    std::array<float, 3> position{};
    std::int32_t parent = -1;
    std::uint32_t flags = 0;
};

struct DffVertex {
    std::array<float, 3> position{};
    std::array<float, 3> normal{};
    bool hasNormal = false;
    std::array<float, 2> uv{};
    bool hasUv = false;
};

struct DffMaterial {
    std::array<std::uint8_t, 4> color{255, 255, 255, 255};
    std::string textureName;
    std::string maskName;
    bool textured = false;
};

struct DffGeometry {
    std::uint32_t flags = 0;
    std::uint32_t materialCount = 0;
    std::vector<DffMaterial> materials;
    std::vector<DffVertex> vertices;
    // RenderWare triangle order is retained as v1, v2, material, v3.
    struct Triangle {
        std::uint16_t v1 = 0, v2 = 0, material = 0, v3 = 0;
    };
    std::vector<Triangle> triangles;
};

struct DffAtomic {
    std::int32_t frameIndex = -1;
    std::int32_t geometryIndex = -1;
    std::uint32_t flags = 0;
};

struct DffDecodeReport {
    std::size_t frames = 0;
    std::size_t geometries = 0;
    std::size_t triangles = 0;
    std::size_t atomics = 0;
    std::vector<std::string> warnings;
};

class DffDecoder {
public:
    bool decode(std::span<const std::byte> bytes,
                std::vector<DffFrame>& frames,
                std::vector<DffGeometry>& geometries,
                std::vector<DffAtomic>& atomics,
                DffDecodeReport& report,
                std::string* error = nullptr) const;
};

} // namespace florida::assets
