#include "touch_controller.h"

#include <algorithm>

namespace florida {
namespace {
constexpr float kLeftZone = 0.42F;
}

Action TouchController::actionAt(float x, float y) {
    // Left half is reserved for movement; right-side regions are action buttons.
    if (x < kLeftZone) {
        if (y < 0.30F) return Action::MoveForward;
        if (y > 0.70F) return Action::MoveBackward;
        return x < 0.20F ? Action::MoveLeft : Action::MoveRight;
    }
    if (y > 0.70F && x > 0.78F) return Action::Sprint;
    if (y > 0.70F) return Action::Jump;
    if (x > 0.78F && y < 0.38F) return Action::Fire;
    if (x > 0.62F && y < 0.38F) return Action::Aim;
    if (x > 0.78F) return Action::Punch;
    if (x > 0.62F) return Action::Camera;
    return Action::EnterVehicle;
}

void TouchController::updatePointer(Pointer& pointer, float x, float y, GameState& state) {
    if (pointer.active) state.setAction(pointer.action, false);
    pointer.action = actionAt(std::clamp(x, 0.0F, 1.0F), std::clamp(y, 0.0F, 1.0F));
    pointer.active = true;
    state.setAction(pointer.action, true);
}

void TouchController::pointerDown(int pointerId, float x, float y, GameState& state) {
    for (auto& pointer : pointers_) {
        if (!pointer.active) {
            pointer.id = pointerId;
            updatePointer(pointer, x, y, state);
            return;
        }
    }
}

void TouchController::pointerMove(int pointerId, float x, float y, GameState& state) {
    for (auto& pointer : pointers_) {
        if (pointer.active && pointer.id == pointerId) {
            updatePointer(pointer, x, y, state);
            return;
        }
    }
}

void TouchController::pointerUp(int pointerId, GameState& state) {
    for (auto& pointer : pointers_) {
        if (pointer.active && pointer.id == pointerId) {
            state.setAction(pointer.action, false);
            pointer = {};
            return;
        }
    }
}

void TouchController::cancelAll(GameState& state) {
    for (auto& pointer : pointers_) {
        if (pointer.active) state.setAction(pointer.action, false);
        pointer = {};
    }
}

} // namespace florida
