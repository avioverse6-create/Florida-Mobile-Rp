#pragma once

namespace florida {

struct HudRect {
    float left;
    float top;
    float right;
    float bottom;
};

struct RadarPoint {
    float x;
    float y;
    bool inside;
};

class HudLayout {
public:
    // Normalized landscape-safe anchors. Rendering is kept separate from game state.
    static constexpr HudRect radar() { return {0.025F, 0.665F, 0.205F, 0.985F}; }
    static constexpr HudRect money() { return {0.765F, 0.025F, 0.985F, 0.095F}; }
    static constexpr HudRect weapon() { return {0.835F, 0.115F, 0.975F, 0.255F}; }
    static constexpr HudRect clock() { return {0.885F, 0.265F, 0.975F, 0.315F}; }
    static constexpr HudRect health() { return {0.785F, 0.345F, 0.975F, 0.375F}; }
    static constexpr HudRect armor() { return {0.785F, 0.385F, 0.975F, 0.415F}; }

    // GTA SA world coordinates are projected into a north-up radar texture.
    static RadarPoint projectToRadar(float worldX, float worldY,
                                     float centerX, float centerY,
                                     float halfExtent);
};

} // namespace florida
