#include "InputManager.h"
#include "Input.h"
#include <imgui.h>

namespace Engine {
namespace Systems {
namespace Input {

InputManager& InputManager::GetInstance() {
    static InputManager instance;
    return instance;
}

void InputManager::UpdateFromImGui() {
    ImGuiIO& io = ImGui::GetIO();
    
    // Update keyboard state
    for (int i = 0; i < 512; ++i) {
        bool isDown = io.KeysDown[i];
        Input::UpdateKeyState(static_cast<KeyCode>(i), isDown);
    }
    
    // Update mouse button state
    Input::UpdateMouseButtonState(0, io.MouseDown[0]);
    Input::UpdateMouseButtonState(1, io.MouseDown[1]);
    Input::UpdateMouseButtonState(2, io.MouseDown[2]);
    
    // Update mouse position
    Input::s_mousePosition.x = static_cast<double>(io.MousePos.x);
    Input::s_mousePosition.y = static_cast<double>(io.MousePos.y);
    Input::s_mousePosition.z = 0.0;
    
    // Update mouse scroll
    Input::s_mouseScrollDelta.x = static_cast<double>(io.MouseWheelH);
    Input::s_mouseScrollDelta.y = static_cast<double>(io.MouseWheel);
    Input::s_mouseScrollDelta.z = 0.0;
}

void InputManager::SetMousePosition(double x, double y) {
    Input::s_mousePosition.x = x;
    Input::s_mousePosition.y = y;
    Input::s_mousePosition.z = 0.0;
}

void InputManager::SetMouseScrollDelta(double x, double y) {
    Input::s_mouseScrollDelta.x = x;
    Input::s_mouseScrollDelta.y = y;
    Input::s_mouseScrollDelta.z = 0.0;
}

bool InputManager::IsKeyboardCaptured() const {
    ImGuiIO& io = ImGui::GetIO();
    return io.WantCaptureKeyboard;
}

bool InputManager::IsMouseCaptured() const {
    ImGuiIO& io = ImGui::GetIO();
    return io.WantCaptureMouse;
}

} // namespace Input
} // namespace Systems
} // namespace Engine
