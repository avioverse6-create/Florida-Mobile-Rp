#include "touch_controller.h"

#include <algorithm>
#include <cmath>

namespace florida {
namespace {
constexpr unsigned kActionCount=static_cast<unsigned>(Action::None);
constexpr float kStickCenterX=0.17F;
constexpr float kStickCenterY=0.78F;
constexpr float kStickRadius=0.14F;
constexpr float kButtonRadius=0.075F;
}

void TouchController::setViewport(int width,int height) {
    if(width>0&&height>0) aspect_=static_cast<float>(width)/static_cast<float>(height);
}

Action TouchController::actionAt(float x,float y) const {
    struct Target { float x,y; Action action; };
    constexpr Target targets[]={
        {0.90F,0.68F,Action::Fire},
        {0.75F,0.68F,Action::Aim},
        {0.90F,0.48F,Action::Punch},
        {0.75F,0.48F,Action::Camera},
        {0.75F,0.88F,Action::Jump},
        {0.90F,0.88F,Action::Sprint}
    };
    for(const auto& target:targets) {
        const float dx=(x-target.x)*aspect_;
        const float dy=(y-target.y);
        const float radius=kButtonRadius*std::min(1.0F,aspect_);
        if(dx*dx+dy*dy<=radius*radius)return target.action;
    }
    return Action::None;
}

void TouchController::syncActions(GameState& state) const {
    for(unsigned action=0;action<kActionCount;++action) {
        bool held=false;
        for(const auto& pointer:pointers_) {
            if(pointer.active&&!pointer.joystick&&
               static_cast<unsigned>(pointer.action)==action) {
                held=true;
                break;
            }
        }
        state.setAction(static_cast<Action>(action),held);
    }
}

void TouchController::syncJoystick(GameState& state) const {
    for(const auto& pointer:pointers_) {
        if(pointer.active&&pointer.joystick) {
            const float radius=kStickRadius*std::min(1.0F,aspect_);
            const float dx=(pointer.x-kStickCenterX)*aspect_;
            const float dy=kStickCenterY-pointer.y;
            float x=dx/radius;
            float y=dy/radius;
            const float magnitude=std::sqrt(x*x+y*y);
            if(magnitude>1.0F){x/=magnitude;y/=magnitude;}
            const float deadZone=0.10F;
            if(magnitude<deadZone){x=0.0F;y=0.0F;}
            else {
                const float adjusted=(magnitude-deadZone)/(1.0F-deadZone);
                const float normalized=magnitude>0.0F?adjusted/magnitude:0.0F;
                x*=normalized;y*=normalized;
            }
            state.setMoveVector(x,y);
            return;
        }
    }
    state.setMoveVector(0.0F,0.0F);
}

void TouchController::updatePointer(Pointer& pointer,float x,float y,GameState& state) {
    pointer.x=std::clamp(x,0.0F,1.0F);
    pointer.y=std::clamp(y,0.0F,1.0F);
    if(pointer.joystick)syncJoystick(state);
    else pointer.action=actionAt(pointer.x,pointer.y);
    syncActions(state);
}

void TouchController::pointerDown(int pointerId,float x,float y,GameState& state) {
    for(auto& pointer:pointers_) {
        if(pointer.active&&pointer.id==pointerId) {
            updatePointer(pointer,x,y,state);
            return;
        }
    }
    for(auto& pointer:pointers_) {
        if(!pointer.active) {
            pointer.id=pointerId;
            pointer.active=true;
            const float radius=kStickRadius*std::min(1.0F,aspect_);
            const float dx=(x-kStickCenterX)*aspect_;
            const float dy=y-kStickCenterY;
            bool stickAlreadyHeld=false;
            for(const auto& other:pointers_)
                if(other.active&&other.joystick)stickAlreadyHeld=true;
            pointer.joystick=!stickAlreadyHeld&&dx*dx+dy*dy<=radius*radius*2.25F;
            updatePointer(pointer,x,y,state);
            return;
        }
    }
}

void TouchController::pointerMove(int pointerId,float x,float y,GameState& state) {
    for(auto& pointer:pointers_) {
        if(pointer.active&&pointer.id==pointerId) {
            updatePointer(pointer,x,y,state);
            return;
        }
    }
}

void TouchController::pointerUp(int pointerId,GameState& state) {
    for(auto& pointer:pointers_) {
        if(pointer.active&&pointer.id==pointerId) {
            pointer={};
            syncJoystick(state);
            syncActions(state);
            return;
        }
    }
}

void TouchController::cancelAll(GameState& state) {
    for(auto& pointer:pointers_)pointer={};
    state.setMoveVector(0.0F,0.0F);
    syncActions(state);
}

} // namespace florida
