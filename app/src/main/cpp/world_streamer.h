#pragma once

#include "world_database.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <unordered_map>

namespace florida::world {

struct WorldRegion {
    std::int32_t gridX = 0;
    std::int32_t gridY = 0;
    std::vector<std::size_t> placementIndices;
};

class WorldStreamer {
public:
    explicit WorldStreamer(float regionSize = 300.0F, int radius = 2);
    void rebuild(const std::vector<ObjectPlacement>& placements);
    std::vector<std::size_t> visiblePlacements(float cameraX, float cameraY,
                                               float maxDistance = 0.0F,
                                               std::size_t maxPlacements = 0U) const;
    std::size_t regionCount() const { return regions_.size(); }

private:
    float regionSize_;
    int radius_;
    std::vector<WorldRegion> regions_;
    std::unordered_map<std::uint64_t, std::size_t> regionLookup_;
    std::vector<std::array<float, 2>> placementPositions_;
    static std::int32_t cell(float value, float size);
};

} // namespace florida::world
