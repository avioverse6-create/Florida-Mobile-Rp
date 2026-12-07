#pragma once

#include "game_state.h"

namespace florida {

class TouchController {
public:
    void setViewport(int width,int height);
    void pointerDown(int pointerId,float normalizedX,float normalizedY,GameState& state);
    void pointerMove(int pointerId,float normalizedX,float normalizedY,GameState& state);
    void pointerUp(int pointerId,GameState& state);
    void cancelAll(GameState& state);

private:
    struct Pointer {
        int id = -1;
        Action action = Action::None;
        bool active = false;
        bool joystick = false;
    };
    Pointer pointers_[10]{};
    float aspect_ = 1.0F;

    static Action actionAt(float x,float y);
    void updatePointer(Pointer& pointer,float x,float y,GameState& state);
    void syncActions(GameState& state) const;
    void syncJoystick(GameState& state) const;
};

} // namespace florida
