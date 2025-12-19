#pragma once

#include "Input.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace Engine {
namespace Systems {
namespace Input {

/**
 * @brief Input action mapping
 */
struct InputAction {
    std::string name;
    std::vector<KeyCode> keys;
    std::vector<std::pair<int, GamepadButton>> gamepadButtons;  // gamepadIndex, button
    bool triggerOnHold = false;  // false = trigger on press, true = trigger on hold
};

/**
 * @brief Input axis mapping
 */
struct InputAxis {
    std::string name;
    KeyCode positiveKey = KeyCode::None;
    KeyCode negativeKey = KeyCode::None;
    std::pair<int, GamepadAxis> gamepadAxis;  // gamepadIndex, axis
    float sensitivity = 1.0f;
    float gravity = 3.0f;  // Return speed when no input
    float deadZone = 0.19f;  // Dead zone for gamepad
};

/**
 * @brief Input Mapping System
 * 
 * Manages input action and axis mappings.
 * Allows remapping controls at runtime.
 */
class InputMapping {
public:
    static InputMapping& GetInstance();
    
    /**
     * @brief Register input action
     */
    void RegisterAction(const InputAction& action);
    
    /**
     * @brief Register input axis
     */
    void RegisterAxis(const InputAxis& axis);
    
    /**
     * @brief Get action value (0.0 or 1.0)
     */
    float GetAction(const std::string& actionName);
    
    /**
     * @brief Get action down (true only on first frame)
     */
    bool GetActionDown(const std::string& actionName);
    
    /**
     * @brief Get action up (true only on first frame)
     */
    bool GetActionUp(const std::string& actionName);
    
    /**
     * @brief Get axis value
     */
    float GetAxis(const std::string& axisName);
    
    /**
     * @brief Get axis raw value (no smoothing)
     */
    float GetAxisRaw(const std::string& axisName);
    
    /**
     * @brief Update input mappings (call every frame)
     */
    void Update();
    
    /**
     * @brief Clear all mappings
     */
    void Clear();

private:
    InputMapping() = default;
    ~InputMapping() = default;
    InputMapping(const InputMapping&) = delete;
    InputMapping& operator=(const InputMapping&) = delete;
    
    std::unordered_map<std::string, InputAction> m_actions;
    std::unordered_map<std::string, InputAxis> m_axes;
    
    // Cached values
    std::unordered_map<std::string, float> m_actionValues;
    std::unordered_map<std::string, float> m_axisValues;
    std::unordered_map<std::string, float> m_axisRawValues;
};

} // namespace Input
} // namespace Systems
} // namespace Engine
