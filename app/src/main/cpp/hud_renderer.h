#pragma once

#include "game_state.h"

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
    void reset();

private:
    unsigned int program_ = 0;
    int viewportLocation_ = -1;
    unsigned int vertexBuffer_ = 0;
};

} // namespace florida::render
