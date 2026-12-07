#include "hud_layout.h"

#include <algorithm>
#include <cmath>

namespace florida {

RadarPoint HudLayout::projectToRadar(float worldX, float worldY,
                                     float centerX, float centerY,
                                     float halfExtent) {
    const float safeExtent = std::max(1.0F, halfExtent);
    const float dx = (worldX - centerX) / safeExtent;
    const float dy = -(worldY - centerY) / safeExtent;
    const float radiusSquared = dx * dx + dy * dy;
    const float radius = std::sqrt(radiusSquared);
    const float scale = radius > 1.0F ? 1.0F / radius : 1.0F;
    return {0.5F + 0.5F * dx * scale,
            0.5F + 0.5F * dy * scale,
            radiusSquared <= 1.0F};
}

} // namespace florida
