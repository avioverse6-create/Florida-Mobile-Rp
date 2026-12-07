#include "game_state.h"

#include <algorithm>
#include <cmath>

namespace florida {
namespace {
constexpr float kPi = 3.14159265358979323846F;
constexpr float kWalkSpeed = 2.2F;
constexpr float kSprintSpeed = 4.0F;
constexpr float kTurnSpeed = 125.0F;
constexpr float kJumpImpulse = 5.2F;
constexpr float kGravity = 14.0F;
constexpr float kCameraSmooth = 8.0F;
constexpr float kMoneyAnimationDuration = 0.8F;

constexpr std::uint32_t bit(Action action) {
    return 1U << static_cast<std::uint8_t>(action);
}
}

GameState::GameState() {
    const float radians=player_.heading*kPi/180.0F;
    camera_.x=player_.x-std::sin(radians)*camera_.followDistance;
    camera_.y=player_.y-std::cos(radians)*camera_.followDistance;
    camera_.z=player_.z+2.0F;
}

void GameState::setAction(Action action, bool pressed) {
    const auto mask = bit(action);
    actionMask_ = pressed ? (actionMask_ | mask) : (actionMask_ & ~mask);
}

void GameState::setMoveVector(float x, float y) {
    const float magnitude=std::sqrt(x*x+y*y);
    if(magnitude>1.0F) { x/=magnitude; y/=magnitude; }
    moveX_=x;
    moveY_=y;
}

bool GameState::isActionActive(Action action) const {
    return (actionMask_ & bit(action)) != 0U;
}

void GameState::addMoney(std::int32_t amount) {
    hud_.money = std::max(0, hud_.money + amount);
    moneyAnimationElapsed_ = 0.0F;
    hud_.moneyAnimation = 0.0F;
}

void GameState::update(float deltaSeconds) {
    const float dt = std::clamp(deltaSeconds, 0.0F, 0.05F);
    const float magnitude=std::clamp(std::sqrt(moveX_*moveX_+moveY_*moveY_),0.0F,1.0F);
    player_.moveInputX=moveX_;
    player_.moveInputY=moveY_;
    if(magnitude>0.08F) {
        const float targetHeading=std::atan2(moveX_,moveY_)*180.0F/kPi;
        float headingDelta=std::fmod(targetHeading-player_.heading+540.0F,360.0F)-180.0F;
        const float maxTurn=kTurnSpeed*dt;
        headingDelta=std::clamp(headingDelta,-maxTurn,maxTurn);
        player_.heading=std::fmod(player_.heading+headingDelta+360.0F,360.0F);
        const float speed=isActionActive(Action::Sprint)?kSprintSpeed:kWalkSpeed;
        const float radians=player_.heading*kPi/180.0F;
        player_.x+=std::sin(radians)*magnitude*speed*dt;
        player_.y+=std::cos(radians)*magnitude*speed*dt;
    }

    // Jump is edge-triggered: holding the touch button cannot auto-hop on landing.
    const bool jumpPressed = isActionActive(Action::Jump)
                          && (previousActionMask_ & (1U << static_cast<unsigned>(Action::Jump))) == 0U;
    if (jumpPressed && player_.z <= 0.001F) verticalVelocity_ = kJumpImpulse;
    const bool cameraPressed = isActionActive(Action::Camera)
        && (previousActionMask_ & (1U << static_cast<unsigned>(Action::Camera))) == 0U;
    if (cameraPressed) {
        if (camera_.followDistance < 4.5F) camera_.followDistance = 5.5F;
        else if (camera_.followDistance < 6.0F) camera_.followDistance = 7.2F;
        else camera_.followDistance = 3.8F;
    }
    verticalVelocity_ -= kGravity * dt;
    player_.z = std::max(0.0F, player_.z + verticalVelocity_ * dt);
    if (player_.z <= 0.0F) verticalVelocity_ = 0.0F;
    previousActionMask_ = actionMask_;

    // Close third-person camera: smoothly follows the player without a distant chase view.
    const float radians = player_.heading * kPi / 180.0F;
    const float targetX = player_.x - std::sin(radians) * camera_.followDistance;
    const float targetY = player_.y - std::cos(radians) * camera_.followDistance;
    const float blend = std::min(1.0F, kCameraSmooth * dt);
    camera_.x += (targetX - camera_.x) * blend;
    camera_.y += (targetY - camera_.y) * blend;
    camera_.z += ((player_.z + 2.0F) - camera_.z) * blend;

    // One in-game minute advances per real second; wrap at midnight.
    gameClockAccumulator_ += dt;
    while (gameClockAccumulator_ >= 1.0F) {
        gameClockAccumulator_ -= 1.0F;
        hud_.gameMinutes = (hud_.gameMinutes + 1U) % 1440U;
    }

    if (moneyAnimationElapsed_ < kMoneyAnimationDuration) {
        moneyAnimationElapsed_ += dt;
        const float t = std::clamp(moneyAnimationElapsed_ / kMoneyAnimationDuration, 0.0F, 1.0F);
        const float eased = 1.0F - (1.0F - t) * (1.0F - t);
        hud_.displayedMoney = static_cast<std::int32_t>(
            static_cast<float>(hud_.money) * eased);
        hud_.moneyAnimation = t;
    } else {
        hud_.displayedMoney = hud_.money;
        hud_.moneyAnimation = 1.0F;
    }
}

} // namespace florida
