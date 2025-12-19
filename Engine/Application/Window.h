#pragma once

#include "../Platform/PlatformAPI.h"
#include <string>
#include <cstdint>

namespace Engine {

/**
 * @brief Window management class
 * 
 * Wraps platform-specific window creation and event handling.
 */
class Window {
public:
    struct WindowDesc {
        std::string title = "Engine Window";
        uint32_t width = 1280;
        uint32_t height = 720;
        bool resizable = true;
        bool vsync = true;
        bool fullscreen = false;
    };
    
    Window();
    ~Window();
    
    /**
     * @brief Create the window
     * @param desc Window description
     * @return true if successful
     */
    bool Create(const WindowDesc& desc);
    
    /**
     * @brief Destroy the window
     */
    void Destroy();
    
    /**
     * @brief Get native window handle
     */
    Platform::WindowHandle GetNativeHandle() const { return m_handle; }
    
    /**
     * @brief Get window width
     */
    uint32_t GetWidth() const { return m_width; }
    
    /**
     * @brief Get window height
     */
    uint32_t GetHeight() const { return m_height; }
    
    /**
     * @brief Check if window should close
     */
    bool ShouldClose() const;
    
    /**
     * @brief Poll window events
     */
    void PollEvents();
    
    /**
     * @brief Get window size
     */
    void GetSize(uint32_t& width, uint32_t& height) const;
    
    /**
     * @brief Set window size
     */
    void SetSize(uint32_t width, uint32_t height);
    
    /**
     * @brief Check if window is created
     */
    bool IsCreated() const { return m_handle != nullptr; }

private:
    Platform::WindowHandle m_handle = nullptr;
    uint32_t m_width = 0;
    uint32_t m_height = 0;
    WindowDesc m_desc;
};

} // namespace Engine
