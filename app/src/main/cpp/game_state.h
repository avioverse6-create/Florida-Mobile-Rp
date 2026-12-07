#pragma once

#include <cstdint>

namespace florida {

enum class Action : std::uint8_t {
    MoveForward, MoveBackward, MoveLeft, MoveRight,
    Sprint, Jump, Punch, Aim, Fire, EnterVehicle, Camera, None
};

struct PlayerState {
    float x = 1752.6039F;
    float y = -1894.1559F;
    float z = 13.5574F;
    float heading = 270.0F;
    float moveInputX = 0.0F;
    float moveInputY = 0.0F;
    float health = 100.0F;
    float armor = 0.0F;
    bool onFoot = true;
};

struct CameraState {
    float x = 0.0F;
    float y = -5.5F;
    float z = 2.2F;
    float yaw = 0.0F;
    float pitch = -10.0F;
    float followDistance = 5.5F;
};

struct HudState {
    std::int32_t money = 4000;
    std::int32_t displayedMoney = 0;
    float moneyAnimation = 0.0F;
    std::uint32_t gameMinutes = 8U * 60U;
    std::uint8_t wantedLevel = 0U;
    bool showRadar = true;
};

class GameState {
public:
    GameState();
    void setAction(Action action, bool pressed);
    void setMoveVector(float x, float y);
    void update(float deltaSeconds);
    void addMoney(std::int32_t amount);

    const PlayerState& player() const { return player_; }
    const CameraState& camera() const { return camera_; }
    const HudState& hud() const { return hud_; }
    bool isActionActive(Action action) const;

private:
    PlayerState player_{};
    CameraState camera_{};
    HudState hud_{};
    std::uint32_t actionMask_ = 0U;
    float moneyAnimationElapsed_ = 0.0F;
    float gameClockAccumulator_ = 0.0F;
    float verticalVelocity_ = 0.0F;
    std::uint32_t previousActionMask_ = 0U;
    float moveX_ = 0.0F;
    float moveY_ = 0.0F;
};

} // namespace florida
