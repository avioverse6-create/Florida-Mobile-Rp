#include "world_streamer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>

namespace florida::world {
namespace {
std::uint64_t key(std::int32_t x, std::int32_t y) {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32U)
         | static_cast<std::uint32_t>(y);
}
}

WorldStreamer::WorldStreamer(float regionSize, int radius)
    : regionSize_(std::max(32.0F, regionSize)), radius_(std::clamp(radius, 1, 8)) {}

std::int32_t WorldStreamer::cell(float value, float size) {
    return static_cast<std::int32_t>(std::floor(value / size));
}

void WorldStreamer::rebuild(const std::vector<ObjectPlacement>& placements) {
    regions_.clear();
    placementPositions_.clear();
    placementPositions_.reserve(placements.size());
    std::unordered_map<std::uint64_t, std::size_t> lookup;
    for (std::size_t i = 0; i < placements.size(); ++i) {
        placementPositions_.push_back({placements[i].x, placements[i].y});
        const auto gx = cell(placements[i].x, regionSize_);
        const auto gy = cell(placements[i].y, regionSize_);
        const auto k = key(gx, gy);
        auto [it, inserted] = lookup.emplace(k, regions_.size());
        if (inserted) regions_.push_back({gx, gy, {}});
        regions_[it->second].placementIndices.push_back(i);
    }
}

std::vector<std::size_t> WorldStreamer::visiblePlacements(float cameraX, float cameraY,
                                                               float maxDistance) const {
    const auto cx = cell(cameraX, regionSize_);
    const auto cy = cell(cameraY, regionSize_);
    struct Candidate { std::size_t index; float distanceSquared; };
    std::vector<Candidate> candidates;
    const bool distanceLimited = std::isfinite(maxDistance) && maxDistance > 0.0F;
    const float maxDistanceSquared = distanceLimited ? maxDistance * maxDistance : 0.0F;
    for (const auto& region : regions_) {
        if (std::abs(region.gridX - cx) > radius_ ||
            std::abs(region.gridY - cy) > radius_) continue;
        for (const auto index : region.placementIndices) {
            if (index >= placementPositions_.size()) continue;
            const float dx = placementPositions_[index][0] - cameraX;
            const float dy = placementPositions_[index][1] - cameraY;
            const float distanceSquared = dx * dx + dy * dy;
            if (distanceLimited && distanceSquared > maxDistanceSquared) continue;
            candidates.push_back({index, distanceSquared});
        }
    }
    std::stable_sort(candidates.begin(), candidates.end(),
        [](const Candidate& a, const Candidate& b) {
            return a.distanceSquared < b.distanceSquared;
        });
    std::vector<std::size_t> visible;
    visible.reserve(candidates.size());
    for (const auto& candidate : candidates) visible.push_back(candidate.index);
    return visible;
}

} // namespace florida::world
