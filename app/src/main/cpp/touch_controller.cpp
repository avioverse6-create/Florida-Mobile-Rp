#include "touch_controller.h"

#include <algorithm>

namespace florida {
namespace {
constexpr float kLeftZone = 0.42F;
constexpr unsigned kActionCount = 11;
}

Action TouchController::actionAt(float x, float y) {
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

void TouchController::syncActions(GameState& state) const {
    // Rebuild the action mask from all active pointers. Releasing one finger
    // must not cancel an action still held by another finger.
    for (unsigned action=0; action<kActionCount; ++action) {
        bool held=false;
        for (const auto& pointer:pointers_) {
            if(pointer.active && static_cast<unsigned>(pointer.action)==action) {
                held=true;
                break;
            }
        }
        state.setAction(static_cast<Action>(action),held);
    }
}

void TouchController::updatePointer(Pointer& pointer,float x,float y,GameState& state) {
    pointer.action=actionAt(std::clamp(x,0.0F,1.0F),std::clamp(y,0.0F,1.0F));
    pointer.active=true;
    syncActions(state);
}

void TouchController::pointerDown(int pointerId,float x,float y,GameState& state) {
    for(auto& pointer:pointers_) {
        if(pointer.active && pointer.id==pointerId) {
            updatePointer(pointer,x,y,state);
            return;
        }
    }
    for(auto& pointer:pointers_) {
        if(!pointer.active) {
            pointer.id=pointerId;
            updatePointer(pointer,x,y,state);
            return;
        }
    }
}

void TouchController::pointerMove(int pointerId,float x,float y,GameState& state) {
    for(auto& pointer:pointers_) {
        if(pointer.active && pointer.id==pointerId) {
            updatePointer(pointer,x,y,state);
            return;
        }
    }
}

void TouchController::pointerUp(int pointerId,GameState& state) {
    for(auto& pointer:pointers_) {
        if(pointer.active && pointer.id==pointerId) {
            pointer={};
            syncActions(state);
            return;
        }
    }
}

void TouchController::cancelAll(GameState& state) {
    for(auto& pointer:pointers_) pointer={};
    syncActions(state);
}

} // namespace florida
