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
    if(!std::isfinite(value)||!std::isfinite(size)||size<=0.0F)return 0;
    const double cellValue=std::floor(static_cast<double>(value)/static_cast<double>(size));
    const double low=static_cast<double>(std::numeric_limits<std::int32_t>::min());
    const double high=static_cast<double>(std::numeric_limits<std::int32_t>::max());
    return static_cast<std::int32_t>(std::clamp(cellValue,low,high));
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
                                                               float maxDistance,
                                                               std::size_t maxPlacements) const {
    if(!std::isfinite(cameraX)||!std::isfinite(cameraY))return {};
    const auto cx = cell(cameraX, regionSize_);
    const auto cy = cell(cameraY, regionSize_);
    struct Candidate { std::size_t index; float distanceSquared; };
    std::vector<Candidate> candidates;
    const bool distanceLimited = std::isfinite(maxDistance) && maxDistance > 0.0F;
    const float maxDistanceSquared = distanceLimited ? maxDistance * maxDistance : 0.0F;
    for (const auto& region : regions_) {
        const auto dxCell=static_cast<std::int64_t>(region.gridX)-static_cast<std::int64_t>(cx);
        const auto dyCell=static_cast<std::int64_t>(region.gridY)-static_cast<std::int64_t>(cy);
        if(std::abs(dxCell)>radius_||std::abs(dyCell)>radius_)continue;
        for (const auto index : region.placementIndices) {
            if (index >= placementPositions_.size()) continue;
            const float px=placementPositions_[index][0];
            const float py=placementPositions_[index][1];
            if(!std::isfinite(px)||!std::isfinite(py))continue;
            const float dx=px-cameraX;
            const float dy=py-cameraY;
            const float distanceSquared=dx*dx+dy*dy;
            if(!std::isfinite(distanceSquared))continue;
            if (distanceLimited && distanceSquared > maxDistanceSquared) continue;
            candidates.push_back({index, distanceSquared});
        }
    }
    std::stable_sort(candidates.begin(), candidates.end(),
        [](const Candidate& a, const Candidate& b) {
            return a.distanceSquared < b.distanceSquared;
        });
    std::vector<std::size_t> visible;
    const std::size_t count=maxPlacements==0U?candidates.size():
        std::min(maxPlacements,candidates.size());
    visible.reserve(count);
    for(std::size_t i=0;i<count;++i)visible.push_back(candidates[i].index);
    return visible;
}

} // namespace florida::world
