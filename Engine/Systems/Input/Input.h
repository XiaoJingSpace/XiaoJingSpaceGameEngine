#pragma once

#include "../../Core/Math/Vector3d.h"
#include <string>
#include <map>

// Forward declaration for InputManager
namespace Engine {
namespace Systems {
namespace Input {
    class InputManager;
}
}
}

namespace Engine {
namespace Systems {
namespace Input {

/**
 * @brief Key codes (similar to Unity KeyCode)
 */
enum class KeyCode {
    None = 0,
    Space = 32,
    Enter = 13,
    Tab = 9,
    Backspace = 8,
    Delete = 127,
    Escape = 27,
    LeftShift = 340,
    RightShift = 344,
    LeftControl = 341,
    RightControl = 345,
    LeftAlt = 342,
    RightAlt = 346,
    LeftArrow = 262,
    RightArrow = 263,
    UpArrow = 264,
    DownArrow = 265,
    A = 65, B = 66, C = 67, D = 68, E = 69, F = 70, G = 71, H = 72,
    I = 73, J = 74, K = 75, L = 76, M = 77, N = 78, O = 79, P = 80,
    Q = 81, R = 82, S = 83, T = 84, U = 85, V = 86, W = 87, X = 88,
    Y = 89, Z = 90,
    Alpha0 = 48, Alpha1 = 49, Alpha2 = 50, Alpha3 = 51, Alpha4 = 52,
    Alpha5 = 53, Alpha6 = 54, Alpha7 = 55, Alpha8 = 56, Alpha9 = 57,
    Mouse0 = 0, Mouse1 = 1, Mouse2 = 2
};

/**
 * @brief Input class (Unity-style)
 * 
 * Provides static methods for input handling
 */
class Input {
public:
    /**
     * @brief Initialize input system
     */
    static void Initialize();
    
    /**
     * @brief Update input state (call every frame)
     */
    static void Update();
    
    /**
     * @brief Shutdown input system
     */
    static void Shutdown();
    
    // Keyboard input
    static bool GetKey(KeyCode key);
    static bool GetKeyDown(KeyCode key);
    static bool GetKeyUp(KeyCode key);
    
    // Mouse input
    static bool GetMouseButton(int button);
    static bool GetMouseButtonDown(int button);
    static bool GetMouseButtonUp(int button);
    static Math::Vector3d GetMousePosition();
    static Math::Vector3d GetMouseScrollDelta();
    
    // Input axis
    static float GetAxis(const std::string& axisName);
    static float GetAxisRaw(const std::string& axisName);
    
    // Register input axis
    static void RegisterAxis(const std::string& axisName, KeyCode positiveKey, KeyCode negativeKey);
    
    // Touch input (for mobile platforms)
    // Note: Touch input support requires platform-specific implementation
    // For now, returns false/0 as placeholder
    // Future implementation would detect touch capability and track touch points
    static bool touchSupported() {
        // TODO: Platform-specific touch detection
        // Windows: Check for touch screen capability
        // Android/iOS: Always supported
        // Desktop Linux: Check for touch input devices
        return false;  // Placeholder - requires platform-specific implementation
    }
    
    static int touchCount() {
        // TODO: Platform-specific touch count
        // Would track active touch points from platform input events
        return 0;  // Placeholder - requires platform-specific implementation
    }
    
    // Gamepad input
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
    
    enum class GamepadAxis {
        LeftStickX = 0,
        LeftStickY = 1,
        RightStickX = 2,
        RightStickY = 3,
        LeftTrigger = 4,
        RightTrigger = 5
    };
    
    static bool GetGamepadButton(int gamepadIndex, GamepadButton button);
    static bool GetGamepadButtonDown(int gamepadIndex, GamepadButton button);
    static bool GetGamepadButtonUp(int gamepadIndex, GamepadButton button);
    static double GetGamepadAxis(int gamepadIndex, GamepadAxis axis);
    static bool IsGamepadConnected(int gamepadIndex);
    
private:
    static bool s_keys[512];
    static bool s_keysDown[512];
    static bool s_keysUp[512];
    static bool s_mouseButtons[3];
    static bool s_mouseButtonsDown[3];
    static bool s_mouseButtonsUp[3];
    static Math::Vector3d s_mousePosition;
    static Math::Vector3d s_mouseScrollDelta;
    
    // Gamepad state (max 4 gamepads)
    static const int MAX_GAMEPADS = 4;
    static bool s_gamepadButtons[MAX_GAMEPADS][16];
    static bool s_gamepadButtonsDown[MAX_GAMEPADS][16];
    static bool s_gamepadButtonsUp[MAX_GAMEPADS][16];
    static double s_gamepadAxes[MAX_GAMEPADS][6];
    static bool s_gamepadConnected[MAX_GAMEPADS];
    
    struct Axis {
        KeyCode positiveKey;
        KeyCode negativeKey;
        float value = 0.0f;
    };
    static std::map<std::string, Axis> s_axes;
    
    static void UpdateKeyState(KeyCode key, bool isDown);
    static void UpdateMouseButtonState(int button, bool isDown);
    
    friend class InputManager;
};

} // namespace Input
} // namespace Systems
} // namespace Engine
