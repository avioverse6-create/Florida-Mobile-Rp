#pragma once

#include "game_state.h"

#include <cstddef>
#include <cstdint>
#include <span>

namespace florida::render {

// Screen-space mobile HUD. All drawing is performed on the GL thread.
class HudRenderer {
public:
    HudRenderer() = default;
    ~HudRenderer() = default;
    HudRenderer(const HudRenderer&) = delete;
    HudRenderer& operator=(const HudRenderer&) = delete;

    bool initialize();
    void draw(const HudState& hud, const PlayerState& player,
              int width, int height);
    bool setRadarAtlas(std::uint32_t width,std::uint32_t height,
                       std::span<const std::byte> rgba);
    void reset();

private:
    unsigned int program_ = 0;
    int viewportLocation_ = -1;
    unsigned int vertexBuffer_ = 0;
    unsigned int radarProgram_ = 0;
    unsigned int radarBuffer_ = 0;
    unsigned int radarTexture_ = 0;
    int radarViewportLocation_ = -1;
    int radarPlayerLocation_ = -1;
    int radarHeadingLocation_ = -1;
    int radarRangeLocation_ = -1;
    int radarSamplerLocation_ = -1;
};

} // namespace florida::render
