#pragma once

#include "Input.h"
#include <imgui.h>

namespace Engine {
namespace Systems {
namespace Input {

/**
 * @brief Input Manager
 * 
 * Manages input state and integrates with ImGui
 */
class InputManager {
public:
    static InputManager& GetInstance();
    
    /**
     * @brief Update input from ImGui
     */
    void UpdateFromImGui();
    
    /**
     * @brief Set mouse position
     */
    void SetMousePosition(double x, double y);
    
    /**
     * @brief Set mouse scroll delta
     */
    void SetMouseScrollDelta(double x, double y);
    
    /**
     * @brief Check if ImGui wants to capture keyboard
     */
    bool IsKeyboardCaptured() const;
    
    /**
     * @brief Check if ImGui wants to capture mouse
     */
    bool IsMouseCaptured() const;

private:
    InputManager() = default;
    ~InputManager() = default;
    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;
};

} // namespace Input
} // namespace Systems
} // namespace Engine
