#include "InputBindings.h"
#include "Input.h"
#include "InputManager.h"
#include "../../Core/Math/Vector2d.h"

extern "C" {

bool Input_GetKey(int key) {
    return Input::GetKey(static_cast<KeyCode>(key));
}

bool Input_GetKeyDown(int key) {
    return Input::GetKeyDown(static_cast<KeyCode>(key));
}

bool Input_GetKeyUp(int key) {
    return Input::GetKeyUp(static_cast<KeyCode>(key));
}

bool Input_GetMouseButton(int button) {
    return Input::GetMouseButton(button);
}

bool Input_GetMouseButtonDown(int button) {
    return Input::GetMouseButtonDown(button);
}

bool Input_GetMouseButtonUp(int button) {
    return Input::GetMouseButtonUp(button);
}

void Input_GetMousePosition(double* x, double* y) {
    if (!x || !y) {
        return;
    }
    
    Math::Vector3d pos = Input::GetMousePosition();
    *x = pos.x;
    *y = pos.y;
}

void Input_GetMouseScrollDelta(double* x, double* y) {
    if (!x || !y) {
        return;
    }
    
    Math::Vector2d delta = Input::GetMouseScrollDelta();
    *x = delta.x;
    *y = delta.y;
}

bool Input_GetGamepadButton(int gamepadIndex, int button) {
    return Input::GetGamepadButton(gamepadIndex, static_cast<GamepadButton>(button));
}

bool Input_GetGamepadButtonDown(int gamepadIndex, int button) {
    return Input::GetGamepadButtonDown(gamepadIndex, static_cast<GamepadButton>(button));
}

bool Input_GetGamepadButtonUp(int gamepadIndex, int button) {
    return Input::GetGamepadButtonUp(gamepadIndex, static_cast<GamepadButton>(button));
}

double Input_GetGamepadAxis(int gamepadIndex, int axis) {
    return Input::GetGamepadAxis(gamepadIndex, static_cast<GamepadAxis>(axis));
}

bool Input_IsGamepadConnected(int gamepadIndex) {
    return Input::IsGamepadConnected(gamepadIndex);
}

} // extern "C"
