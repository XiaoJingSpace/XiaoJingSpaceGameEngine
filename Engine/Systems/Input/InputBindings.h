#pragma once

#include "../../Core/Export.h"
#include "../../Core/Math/Vector2d.h"
#include "../../Core/Math/Vector3d.h"

#ifdef _WIN32
    #define ENGINE_API __declspec(dllexport)
#else
    #define ENGINE_API __attribute__((visibility("default")))
#endif

extern "C" {

/**
 * @brief Input Bindings for C# P/Invoke
 * 
 * Provides C-style exported functions for C# to access input system
 */

// ========== Keyboard Input ==========

/**
 * @brief Get key state
 * @param key Key code (see KeyCode enum)
 * @return true if key is pressed
 */
ENGINE_API bool Input_GetKey(int key);

/**
 * @brief Get key down state (true only on first frame)
 * @param key Key code
 * @return true if key was pressed this frame
 */
ENGINE_API bool Input_GetKeyDown(int key);

/**
 * @brief Get key up state (true only on first frame)
 * @param key Key code
 * @return true if key was released this frame
 */
ENGINE_API bool Input_GetKeyUp(int key);

// ========== Mouse Input ==========

/**
 * @brief Get mouse button state
 * @param button Button index (0=left, 1=right, 2=middle)
 * @return true if button is pressed
 */
ENGINE_API bool Input_GetMouseButton(int button);

/**
 * @brief Get mouse button down state
 * @param button Button index
 * @return true if button was pressed this frame
 */
ENGINE_API bool Input_GetMouseButtonDown(int button);

/**
 * @brief Get mouse button up state
 * @param button Button index
 * @return true if button was released this frame
 */
ENGINE_API bool Input_GetMouseButtonUp(int button);

/**
 * @brief Get mouse position
 * @param x Output X coordinate
 * @param y Output Y coordinate
 */
ENGINE_API void Input_GetMousePosition(double* x, double* y);

/**
 * @brief Get mouse scroll delta
 * @param x Output X scroll delta
 * @param y Output Y scroll delta
 */
ENGINE_API void Input_GetMouseScrollDelta(double* x, double* y);

// ========== Gamepad Input ==========

/**
 * @brief Get gamepad button state
 * @param gamepadIndex Gamepad index (0-3)
 * @param button Button index (see GamepadButton enum)
 * @return true if button is pressed
 */
ENGINE_API bool Input_GetGamepadButton(int gamepadIndex, int button);

/**
 * @brief Get gamepad button down state
 * @param gamepadIndex Gamepad index
 * @param button Button index
 * @return true if button was pressed this frame
 */
ENGINE_API bool Input_GetGamepadButtonDown(int gamepadIndex, int button);

/**
 * @brief Get gamepad button up state
 * @param gamepadIndex Gamepad index
 * @param button Button index
 * @return true if button was released this frame
 */
ENGINE_API bool Input_GetGamepadButtonUp(int gamepadIndex, int button);

/**
 * @brief Get gamepad axis value
 * @param gamepadIndex Gamepad index
 * @param axis Axis index (see GamepadAxis enum)
 * @return Axis value (-1.0 to 1.0)
 */
ENGINE_API double Input_GetGamepadAxis(int gamepadIndex, int axis);

/**
 * @brief Check if gamepad is connected
 * @param gamepadIndex Gamepad index
 * @return true if gamepad is connected
 */
ENGINE_API bool Input_IsGamepadConnected(int gamepadIndex);

} // extern "C"
