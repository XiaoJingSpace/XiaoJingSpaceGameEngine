#include "InputMapping.h"
#include "Input.h"
#include "../../Core/Log.h"

namespace Engine {
namespace Systems {
namespace Input {

InputMapping& InputMapping::GetInstance() {
    static InputMapping instance;
    return instance;
}

void InputMapping::RegisterAction(const InputAction& action) {
    m_actions[action.name] = action;
}

void InputMapping::RegisterAxis(const InputAxis& axis) {
    m_axes[axis.name] = axis;
}

float InputMapping::GetAction(const std::string& actionName) {
    auto it = m_actionValues.find(actionName);
    if (it != m_actionValues.end()) {
        return it->second;
    }
    return 0.0f;
}

bool InputMapping::GetActionDown(const std::string& actionName) {
    auto it = m_actions.find(actionName);
    if (it == m_actions.end()) {
        return false;
    }
    
    const InputAction& action = it->second;
    
    // Check keyboard keys
    for (KeyCode key : action.keys) {
        if (Input::GetKeyDown(key)) {
            return true;
        }
    }
    
    // Check gamepad buttons
    for (const auto& pair : action.gamepadButtons) {
        int gamepadIndex = pair.first;
        GamepadButton button = pair.second;
        if (Input::GetGamepadButtonDown(gamepadIndex, button)) {
            return true;
        }
    }
    
    return false;
}

bool InputMapping::GetActionUp(const std::string& actionName) {
    auto it = m_actions.find(actionName);
    if (it == m_actions.end()) {
        return false;
    }
    
    const InputAction& action = it->second;
    
    // Check keyboard keys
    for (KeyCode key : action.keys) {
        if (Input::GetKeyUp(key)) {
            return true;
        }
    }
    
    // Check gamepad buttons
    for (const auto& pair : action.gamepadButtons) {
        int gamepadIndex = pair.first;
        GamepadButton button = pair.second;
        if (Input::GetGamepadButtonUp(gamepadIndex, button)) {
            return true;
        }
    }
    
    return false;
}

float InputMapping::GetAxis(const std::string& axisName) {
    auto it = m_axisValues.find(axisName);
    if (it != m_axisValues.end()) {
        return it->second;
    }
    return 0.0f;
}

float InputMapping::GetAxisRaw(const std::string& axisName) {
    auto it = m_axisRawValues.find(axisName);
    if (it != m_axisRawValues.end()) {
        return it->second;
    }
    return 0.0f;
}

void InputMapping::Update() {
    // Update action values
    for (auto& pair : m_actions) {
        const InputAction& action = pair.second;
        float value = 0.0f;
        
        // Check keyboard keys
        for (KeyCode key : action.keys) {
            if (action.triggerOnHold) {
                if (Input::GetKey(key)) {
                    value = 1.0f;
                    break;
                }
            } else {
                if (Input::GetKeyDown(key)) {
                    value = 1.0f;
                    break;
                }
            }
        }
        
        // Check gamepad buttons
        if (value == 0.0f) {
            for (const auto& gamepadPair : action.gamepadButtons) {
                int gamepadIndex = gamepadPair.first;
                GamepadButton button = gamepadPair.second;
                if (action.triggerOnHold) {
                    if (Input::GetGamepadButton(gamepadIndex, button)) {
                        value = 1.0f;
                        break;
                    }
                } else {
                    if (Input::GetGamepadButtonDown(gamepadIndex, button)) {
                        value = 1.0f;
                        break;
                    }
                }
            }
        }
        
        m_actionValues[pair.first] = value;
    }
    
    // Update axis values
    for (auto& pair : m_axes) {
        const InputAxis& axis = pair.second;
        float rawValue = 0.0f;
        
        // Get keyboard input
        if (axis.positiveKey != KeyCode::None || axis.negativeKey != KeyCode::None) {
            if (Input::GetKey(axis.positiveKey)) {
                rawValue += 1.0f;
            }
            if (Input::GetKey(axis.negativeKey)) {
                rawValue -= 1.0f;
            }
        }
        
        // Get gamepad input
        if (axis.gamepadAxis.first >= 0) {
            double gamepadValue = Input::GetGamepadAxis(axis.gamepadAxis.first, axis.gamepadAxis.second);
            
            // Apply dead zone
            if (std::abs(gamepadValue) > axis.deadZone) {
                // Normalize from dead zone to 1.0
                double sign = gamepadValue > 0 ? 1.0 : -1.0;
                double normalized = (std::abs(gamepadValue) - axis.deadZone) / (1.0 - axis.deadZone);
                rawValue += static_cast<float>(sign * normalized);
            }
        }
        
        // Clamp to -1.0 to 1.0
        rawValue = std::max(-1.0f, std::min(1.0f, rawValue));
        m_axisRawValues[pair.first] = rawValue;
        
        // Apply smoothing (gravity)
        float& currentValue = m_axisValues[pair.first];
        if (std::abs(rawValue) < 0.01f) {
            // Return to zero with gravity
            if (currentValue > 0.0f) {
                currentValue = std::max(0.0f, currentValue - axis.gravity * 0.016f);  // Assume 60 FPS
            } else if (currentValue < 0.0f) {
                currentValue = std::min(0.0f, currentValue + axis.gravity * 0.016f);
            }
        } else {
            // Move towards raw value
            float delta = rawValue - currentValue;
            currentValue += delta * axis.sensitivity * 0.016f;  // Assume 60 FPS
        }
        
        // Clamp final value
        currentValue = std::max(-1.0f, std::min(1.0f, currentValue));
    }
}

void InputMapping::Clear() {
    m_actions.clear();
    m_axes.clear();
    m_actionValues.clear();
    m_axisValues.clear();
    m_axisRawValues.clear();
}

} // namespace Input
} // namespace Systems
} // namespace Engine
