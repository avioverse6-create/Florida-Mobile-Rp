#pragma once

#include "dff_decoder.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace florida::render {

struct MeshVertex {
    std::array<float, 3> position{};
    std::array<float, 3> normal{};
    std::array<float, 2> uv{};
};

struct MeshRange {
    std::size_t firstIndex = 0;
    std::size_t indexCount = 0;
    std::int32_t frameIndex = -1;
    std::int32_t geometryIndex = -1;
    std::uint32_t materialIndex = 0;
};

struct MeshBuildReport {
    std::size_t sourceAtomics = 0;
    std::size_t builtMeshes = 0;
    std::size_t materialRanges = 0;
    std::size_t vertices = 0;
    std::size_t indices = 0;
    std::size_t generatedNormals = 0;
    std::vector<std::string> warnings;
};

class DffMeshBuilder {
public:
    bool build(const std::vector<assets::DffFrame>& frames,
               const std::vector<assets::DffGeometry>& geometries,
               const std::vector<assets::DffAtomic>& atomics,
               std::vector<MeshVertex>& vertices,
               std::vector<std::uint32_t>& indices,
               std::vector<MeshRange>& ranges,
               MeshBuildReport& report,
               std::string* error = nullptr) const;
};

} // namespace florida::render
