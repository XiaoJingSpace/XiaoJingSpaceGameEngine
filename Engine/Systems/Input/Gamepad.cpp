#include "Gamepad.h"
#include "Input.h"
#include "../../Core/Log.h"
#include <cstring>

#ifdef _WIN32
// XInput for Windows
#include <XInput.h>
#pragma comment(lib, "xinput.lib")
#else
// GameController API for Linux/macOS
// Note: Requires SDL2 library to be linked
#include <SDL2/SDL.h>
#include <SDL2/SDL_gamecontroller.h>
#endif

namespace Engine {
namespace Systems {
namespace Input {

Gamepad::Gamepad(int index)
    : m_index(index)
    , m_connected(false)
{
    if (index < 0 || index >= 4) {
        Core::Log::WarningFmt("Gamepad::Gamepad: Invalid gamepad index: %d", index);
        return;
    }
    
    Update();
}

void Gamepad::Update() {
    // Clear one-frame states
    std::memcpy(m_buttonsLastFrame, m_buttons, sizeof(m_buttons));
    std::memset(m_buttonsDown, 0, sizeof(m_buttonsDown));
    std::memset(m_buttonsUp, 0, sizeof(m_buttonsUp));
    
#ifdef _WIN32
    UpdateXInput();
#else
    UpdateGameController();
#endif
    
    // Detect button down/up events
    for (int i = 0; i < 16; ++i) {
        if (m_buttons[i] && !m_buttonsLastFrame[i]) {
            m_buttonsDown[i] = true;
        }
        if (!m_buttons[i] && m_buttonsLastFrame[i]) {
            m_buttonsUp[i] = true;
        }
    }
}

bool Gamepad::GetButton(GamepadButton button) const {
    int index = static_cast<int>(button);
    if (index >= 0 && index < 16) {
        return m_buttons[index];
    }
    return false;
}

bool Gamepad::GetButtonDown(GamepadButton button) const {
    int index = static_cast<int>(button);
    if (index >= 0 && index < 16) {
        return m_buttonsDown[index];
    }
    return false;
}

bool Gamepad::GetButtonUp(GamepadButton button) const {
    int index = static_cast<int>(button);
    if (index >= 0 && index < 16) {
        return m_buttonsUp[index];
    }
    return false;
}

double Gamepad::GetAxis(GamepadAxis axis) const {
    int index = static_cast<int>(axis);
    if (index >= 0 && index < 6) {
        return m_axes[index];
    }
    return 0.0;
}

void Gamepad::SetVibration(float leftMotor, float rightMotor) {
    if (!m_connected) {
        return;
    }
    
    // Clamp values to valid range
    leftMotor = std::max(0.0f, std::min(1.0f, leftMotor));
    rightMotor = std::max(0.0f, std::min(1.0f, rightMotor));
    
#ifdef _WIN32
    XINPUT_VIBRATION vibration;
    vibration.wLeftMotorSpeed = static_cast<WORD>(leftMotor * 65535.0f);
    vibration.wRightMotorSpeed = static_cast<WORD>(rightMotor * 65535.0f);
    XInputSetState(static_cast<DWORD>(m_index), &vibration);
#else
    // Implement vibration for Linux/macOS using SDL_Haptic
    // Note: Requires SDL2 library to be linked
    SDL_GameController* controller = SDL_GameControllerOpen(m_index);
    if (controller) {
        SDL_Joystick* joystick = SDL_GameControllerGetJoystick(controller);
        if (joystick) {
            SDL_Haptic* haptic = SDL_HapticOpenFromJoystick(joystick);
            if (haptic) {
                // Initialize haptic for simple rumble
                if (SDL_HapticRumbleInit(haptic) == 0) {
                    // Use average of left and right motor for rumble strength
                    float rumbleStrength = (leftMotor + rightMotor) * 0.5f;
                    SDL_HapticRumblePlay(haptic, rumbleStrength, 0);  // Duration 0 = infinite until stopped
                }
                // Note: Don't close haptic here - keep it open for continuous vibration
                // SDL_HapticClose(haptic);
            }
        }
        // Note: Don't close controller here - it's managed by SDL
        // SDL_GameControllerClose(controller);
    }
#endif
}

void Gamepad::UpdateXInput() {
#ifdef _WIN32
    XINPUT_STATE state;
    DWORD result = XInputGetState(static_cast<DWORD>(m_index), &state);
    
    if (result == ERROR_SUCCESS) {
        m_connected = true;
        
        // Update buttons
        m_buttons[static_cast<int>(GamepadButton::A)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_A) != 0;
        m_buttons[static_cast<int>(GamepadButton::B)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_B) != 0;
        m_buttons[static_cast<int>(GamepadButton::X)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_X) != 0;
        m_buttons[static_cast<int>(GamepadButton::Y)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_Y) != 0;
        m_buttons[static_cast<int>(GamepadButton::LeftBumper)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0;
        m_buttons[static_cast<int>(GamepadButton::RightBumper)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
        m_buttons[static_cast<int>(GamepadButton::Back)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_BACK) != 0;
        m_buttons[static_cast<int>(GamepadButton::Start)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_START) != 0;
        m_buttons[static_cast<int>(GamepadButton::LeftStick)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB) != 0;
        m_buttons[static_cast<int>(GamepadButton::RightStick)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) != 0;
        m_buttons[static_cast<int>(GamepadButton::DPadUp)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP) != 0;
        m_buttons[static_cast<int>(GamepadButton::DPadRight)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) != 0;
        m_buttons[static_cast<int>(GamepadButton::DPadDown)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) != 0;
        m_buttons[static_cast<int>(GamepadButton::DPadLeft)] = (state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) != 0;
        
        // Update axes (normalize to -1.0 to 1.0)
        m_axes[static_cast<int>(GamepadAxis::LeftStickX)] = state.Gamepad.sThumbLX / 32767.0;
        m_axes[static_cast<int>(GamepadAxis::LeftStickY)] = state.Gamepad.sThumbLY / 32767.0;
        m_axes[static_cast<int>(GamepadAxis::RightStickX)] = state.Gamepad.sThumbRX / 32767.0;
        m_axes[static_cast<int>(GamepadAxis::RightStickY)] = state.Gamepad.sThumbRY / 32767.0;
        m_axes[static_cast<int>(GamepadAxis::LeftTrigger)] = state.Gamepad.bLeftTrigger / 255.0;
        m_axes[static_cast<int>(GamepadAxis::RightTrigger)] = state.Gamepad.bRightTrigger / 255.0;
        
        // Get gamepad name
        XINPUT_CAPABILITIES caps;
        if (XInputGetCapabilities(static_cast<DWORD>(m_index), 0, &caps) == ERROR_SUCCESS) {
            m_name = "XInput Gamepad";
        }
    } else {
        m_connected = false;
        std::memset(m_buttons, 0, sizeof(m_buttons));
        std::memset(m_axes, 0, sizeof(m_axes));
    }
#else
    m_connected = false;
#endif
}

void Gamepad::UpdateGameController() {
    // Implement using SDL_GameController
    // Note: Requires SDL2 library to be linked
#ifndef _WIN32
    // Initialize SDL if not already initialized
    static bool sdlInitialized = false;
    if (!sdlInitialized) {
        if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) < 0) {
            Core::Log::WarningFmt("Gamepad::UpdateGameController: Failed to initialize SDL gamecontroller subsystem: %s", SDL_GetError());
            m_connected = false;
            return;
        }
        sdlInitialized = true;
    }
    
    // Open game controller
    SDL_GameController* controller = SDL_GameControllerOpen(m_index);
    if (controller == nullptr) {
        m_connected = false;
        std::memset(m_buttons, 0, sizeof(m_buttons));
        std::memset(m_axes, 0, sizeof(m_axes));
        return;
    }
    
    m_connected = true;
    const char* name = SDL_GameControllerName(controller);
    if (name) {
        m_name = name;
    } else {
        m_name = "SDL Gamepad";
    }
    
    // Update button states
    m_buttons[static_cast<int>(GamepadButton::A)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_A) != 0;
    m_buttons[static_cast<int>(GamepadButton::B)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_B) != 0;
    m_buttons[static_cast<int>(GamepadButton::X)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_X) != 0;
    m_buttons[static_cast<int>(GamepadButton::Y)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_Y) != 0;
    m_buttons[static_cast<int>(GamepadButton::LeftBumper)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
    m_buttons[static_cast<int>(GamepadButton::RightBumper)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0;
    m_buttons[static_cast<int>(GamepadButton::Back)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_BACK) != 0;
    m_buttons[static_cast<int>(GamepadButton::Start)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_START) != 0;
    m_buttons[static_cast<int>(GamepadButton::LeftStick)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_LEFTSTICK) != 0;
    m_buttons[static_cast<int>(GamepadButton::RightStick)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSTICK) != 0;
    m_buttons[static_cast<int>(GamepadButton::DPadUp)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0;
    m_buttons[static_cast<int>(GamepadButton::DPadRight)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;
    m_buttons[static_cast<int>(GamepadButton::DPadDown)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0;
    m_buttons[static_cast<int>(GamepadButton::DPadLeft)] = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
    
    // Update axis values (normalize from -32768 to 32767 to -1.0 to 1.0)
    Sint16 leftX = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
    Sint16 leftY = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
    Sint16 rightX = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTX);
    Sint16 rightY = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTY);
    Sint16 leftTrigger = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    Sint16 rightTrigger = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
    
    m_axes[static_cast<int>(GamepadAxis::LeftStickX)] = leftX / 32768.0;
    m_axes[static_cast<int>(GamepadAxis::LeftStickY)] = -leftY / 32768.0;  // Invert Y axis
    m_axes[static_cast<int>(GamepadAxis::RightStickX)] = rightX / 32768.0;
    m_axes[static_cast<int>(GamepadAxis::RightStickY)] = -rightY / 32768.0;  // Invert Y axis
    m_axes[static_cast<int>(GamepadAxis::LeftTrigger)] = leftTrigger / 32768.0;
    m_axes[static_cast<int>(GamepadAxis::RightTrigger)] = rightTrigger / 32768.0;
    
    // Note: We don't close the controller here as SDL manages it internally
    // SDL_GameControllerClose(controller);
#else
    // Windows uses XInput, handled in UpdateXInput()
    m_connected = false;
#endif
}

} // namespace Input
} // namespace Systems
} // namespace Engine
