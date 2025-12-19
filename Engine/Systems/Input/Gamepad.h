#pragma once

#include <cstdint>
#include <string>

namespace Engine {
namespace Systems {
namespace Input {

/**
 * @brief Gamepad button
 */
enum class GamepadButton {
    A = 0,
    B = 1,
    X = 2,
    Y = 3,
    LeftBumper = 4,
    RightBumper = 5,
    Back = 6,
    Start = 7,
    LeftStick = 8,
    RightStick = 9,
    DPadUp = 10,
    DPadRight = 11,
    DPadDown = 12,
    DPadLeft = 13
};

/**
 * @brief Gamepad axis
 */
enum class GamepadAxis {
    LeftStickX = 0,
    LeftStickY = 1,
    RightStickX = 2,
    RightStickY = 3,
    LeftTrigger = 4,
    RightTrigger = 5
};

/**
 * @brief Gamepad class
 * 
 * Represents a gamepad/controller device.
 * Supports XInput (Windows) and GameController (Linux/macOS).
 */
class Gamepad {
public:
    /**
     * @brief Constructor
     * @param index Gamepad index (0-3)
     */
    explicit Gamepad(int index);
    
    /**
     * @brief Update gamepad state
     */
    void Update();
    
    /**
     * @brief Check if gamepad is connected
     */
    bool IsConnected() const { return m_connected; }
    
    /**
     * @brief Get gamepad name
     */
    const std::string& GetName() const { return m_name; }
    
    /**
     * @brief Check if button is pressed
     */
    bool GetButton(GamepadButton button) const;
    
    /**
     * @brief Check if button was pressed this frame
     */
    bool GetButtonDown(GamepadButton button) const;
    
    /**
     * @brief Check if button was released this frame
     */
    bool GetButtonUp(GamepadButton button) const;
    
    /**
     * @brief Get axis value (-1.0 to 1.0)
     */
    double GetAxis(GamepadAxis axis) const;
    
    /**
     * @brief Set vibration (0.0 to 1.0)
     */
    void SetVibration(float leftMotor, float rightMotor);

private:
    int m_index;
    bool m_connected = false;
    std::string m_name;
    
    // Button states
    bool m_buttons[16] = {false};
    bool m_buttonsDown[16] = {false};
    bool m_buttonsUp[16] = {false};
    bool m_buttonsLastFrame[16] = {false};
    
    // Axis values
    double m_axes[6] = {0.0};
    
    // Platform-specific implementation
    void UpdateXInput();  // Windows
    void UpdateGameController();  // Linux/macOS
};

} // namespace Input
} // namespace Systems
} // namespace Engine
