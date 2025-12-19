#include "Input.h"
#include "InputManager.h"
#include "Gamepad.h"
#include <cstring>
#include <algorithm>
#include <memory>
#include <array>
#include <cstdint>

namespace Engine {
namespace Systems {
namespace Input {

bool Input::s_keys[512] = {false};
bool Input::s_keysDown[512] = {false};
bool Input::s_keysUp[512] = {false};
bool Input::s_mouseButtons[3] = {false};
bool Input::s_mouseButtonsDown[3] = {false};
bool Input::s_mouseButtonsUp[3] = {false};
Math::Vector3d Input::s_mousePosition = Math::Vector3d::zero;
Math::Vector3d Input::s_mouseScrollDelta = Math::Vector3d::zero;
std::map<std::string, Input::Axis> Input::s_axes;

bool Input::s_gamepadButtons[MAX_GAMEPADS][16] = {{false}};
bool Input::s_gamepadButtonsDown[MAX_GAMEPADS][16] = {{false}};
bool Input::s_gamepadButtonsUp[MAX_GAMEPADS][16] = {{false}};
double Input::s_gamepadAxes[MAX_GAMEPADS][6] = {{0.0}};
bool Input::s_gamepadConnected[MAX_GAMEPADS] = {false};

void Input::Initialize() {
    memset(s_keys, 0, sizeof(s_keys));
    memset(s_keysDown, 0, sizeof(s_keysDown));
    memset(s_keysUp, 0, sizeof(s_keysUp));
    memset(s_mouseButtons, 0, sizeof(s_mouseButtons));
    memset(s_mouseButtonsDown, 0, sizeof(s_mouseButtonsDown));
    memset(s_mouseButtonsUp, 0, sizeof(s_mouseButtonsUp));
    
    // Register default axes
    RegisterAxis("Horizontal", KeyCode::D, KeyCode::A);
    RegisterAxis("Vertical", KeyCode::W, KeyCode::S);
}

void Input::Update() {
    // Clear one-frame states
    memset(s_keysDown, 0, sizeof(s_keysDown));
    memset(s_keysUp, 0, sizeof(s_keysUp));
    memset(s_mouseButtonsDown, 0, sizeof(s_mouseButtonsDown));
    memset(s_mouseButtonsUp, 0, sizeof(s_mouseButtonsUp));
    memset(s_gamepadButtonsDown, 0, sizeof(s_gamepadButtonsDown));
    memset(s_gamepadButtonsUp, 0, sizeof(s_gamepadButtonsUp));
    
    // Reset scroll delta
    s_mouseScrollDelta = Math::Vector3d::zero;
    
    // Update axis values
    for (auto& pair : s_axes) {
        float value = 0.0f;
        if (GetKey(pair.second.positiveKey)) {
            value += 1.0f;
        }
        if (GetKey(pair.second.negativeKey)) {
            value -= 1.0f;
        }
        pair.second.value = value;
    }
    
    // Update gamepad state using Gamepad class
    static std::array<std::unique_ptr<Gamepad>, MAX_GAMEPADS> s_gamepads;
    static bool s_gamepadsInitialized = false;
    
    if (!s_gamepadsInitialized) {
        for (int i = 0; i < MAX_GAMEPADS; ++i) {
            s_gamepads[i] = std::make_unique<Gamepad>(i);
        }
        s_gamepadsInitialized = true;
    }
    
    for (int i = 0; i < MAX_GAMEPADS; ++i) {
        if (s_gamepads[i]) {
            s_gamepads[i]->Update();
            
            // Update static arrays from Gamepad
            s_gamepadConnected[i] = s_gamepads[i]->IsConnected();
            
            if (s_gamepadConnected[i]) {
                // Update button states (detect down/up events)
                for (int j = 0; j < 16; ++j) {
                    bool currentState = s_gamepads[i]->GetButton(static_cast<GamepadButton>(j));
                    bool wasDown = s_gamepadButtons[i][j];
                    s_gamepadButtons[i][j] = currentState;
                    
                    if (currentState && !wasDown) {
                        s_gamepadButtonsDown[i][j] = true;
                    } else if (!currentState && wasDown) {
                        s_gamepadButtonsUp[i][j] = true;
                    }
                }
                
                // Update axes
                for (int j = 0; j < 6; ++j) {
                    s_gamepadAxes[i][j] = s_gamepads[i]->GetAxis(static_cast<GamepadAxis>(j));
                }
            } else {
                // Clear gamepad state if disconnected
                std::memset(s_gamepadButtons[i], 0, sizeof(s_gamepadButtons[i]));
                std::memset(s_gamepadAxes[i], 0, sizeof(s_gamepadAxes[i]));
            }
        }
    }
}

void Input::Shutdown() {
    s_axes.clear();
}

bool Input::GetKey(KeyCode key) {
    int index = static_cast<int>(key);
    if (index >= 0 && index < 512) {
        return s_keys[index];
    }
    return false;
}

bool Input::GetKeyDown(KeyCode key) {
    int index = static_cast<int>(key);
    if (index >= 0 && index < 512) {
        return s_keysDown[index];
    }
    return false;
}

bool Input::GetKeyUp(KeyCode key) {
    int index = static_cast<int>(key);
    if (index >= 0 && index < 512) {
        return s_keysUp[index];
    }
    return false;
}

bool Input::GetMouseButton(int button) {
    if (button >= 0 && button < 3) {
        return s_mouseButtons[button];
    }
    return false;
}

bool Input::GetMouseButtonDown(int button) {
    if (button >= 0 && button < 3) {
        return s_mouseButtonsDown[button];
    }
    return false;
}

bool Input::GetMouseButtonUp(int button) {
    if (button >= 0 && button < 3) {
        return s_mouseButtonsUp[button];
    }
    return false;
}

Math::Vector3d Input::GetMousePosition() {
    return s_mousePosition;
}

Math::Vector3d Input::GetMouseScrollDelta() {
    return s_mouseScrollDelta;
}

float Input::GetAxis(const std::string& axisName) {
    auto it = s_axes.find(axisName);
    if (it != s_axes.end()) {
        return it->second.value;
    }
    return 0.0f;
}

float Input::GetAxisRaw(const std::string& axisName) {
    return GetAxis(axisName);  // Same as GetAxis for now
}

void Input::RegisterAxis(const std::string& axisName, KeyCode positiveKey, KeyCode negativeKey) {
    Axis axis;
    axis.positiveKey = positiveKey;
    axis.negativeKey = negativeKey;
    s_axes[axisName] = axis;
}

void Input::UpdateKeyState(KeyCode key, bool isDown) {
    int index = static_cast<int>(key);
    if (index >= 0 && index < 512) {
        bool wasDown = s_keys[index];
        s_keys[index] = isDown;
        
        if (isDown && !wasDown) {
            s_keysDown[index] = true;
        } else if (!isDown && wasDown) {
            s_keysUp[index] = true;
        }
    }
}

void Input::UpdateMouseButtonState(int button, bool isDown) {
    if (button >= 0 && button < 3) {
        bool wasDown = s_mouseButtons[button];
        s_mouseButtons[button] = isDown;
        
        if (isDown && !wasDown) {
            s_mouseButtonsDown[button] = true;
        } else if (!isDown && wasDown) {
            s_mouseButtonsUp[button] = true;
        }
    }
}

bool Input::GetGamepadButton(int gamepadIndex, GamepadButton button) {
    if (gamepadIndex >= 0 && gamepadIndex < MAX_GAMEPADS) {
        int buttonIndex = static_cast<int>(button);
        if (buttonIndex >= 0 && buttonIndex < 16) {
            return s_gamepadButtons[gamepadIndex][buttonIndex];
        }
    }
    return false;
}

bool Input::GetGamepadButtonDown(int gamepadIndex, GamepadButton button) {
    if (gamepadIndex >= 0 && gamepadIndex < MAX_GAMEPADS) {
        int buttonIndex = static_cast<int>(button);
        if (buttonIndex >= 0 && buttonIndex < 16) {
            return s_gamepadButtonsDown[gamepadIndex][buttonIndex];
        }
    }
    return false;
}

bool Input::GetGamepadButtonUp(int gamepadIndex, GamepadButton button) {
    if (gamepadIndex >= 0 && gamepadIndex < MAX_GAMEPADS) {
        int buttonIndex = static_cast<int>(button);
        if (buttonIndex >= 0 && buttonIndex < 16) {
            return s_gamepadButtonsUp[gamepadIndex][buttonIndex];
        }
    }
    return false;
}

double Input::GetGamepadAxis(int gamepadIndex, GamepadAxis axis) {
    if (gamepadIndex >= 0 && gamepadIndex < MAX_GAMEPADS) {
        int axisIndex = static_cast<int>(axis);
        if (axisIndex >= 0 && axisIndex < 6) {
            return s_gamepadAxes[gamepadIndex][axisIndex];
        }
    }
    return 0.0;
}

bool Input::IsGamepadConnected(int gamepadIndex) {
    if (gamepadIndex >= 0 && gamepadIndex < MAX_GAMEPADS) {
        return s_gamepadConnected[gamepadIndex];
    }
    return false;
}

} // namespace Input
} // namespace Systems
} // namespace Engine
