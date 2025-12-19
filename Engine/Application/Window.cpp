#include "Window.h"
#include "../Platform/PlatformManager.h"
#include <cassert>

namespace Engine {

Window::Window() {
}

Window::~Window() {
    Destroy();
}

bool Window::Create(const WindowDesc& desc) {
    if (m_handle != nullptr) {
        return false; // Already created
    }
    
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform) {
        return false;
    }
    
    Platform::WindowDesc platformDesc;
    platformDesc.title = desc.title;
    platformDesc.width = desc.width;
    platformDesc.height = desc.height;
    platformDesc.fullscreen = desc.fullscreen;
    platformDesc.resizable = desc.resizable;
    platformDesc.vsync = desc.vsync;
    
    m_handle = platform->CreateWindow(platformDesc);
    if (!m_handle) {
        return false;
    }
    
    m_width = desc.width;
    m_height = desc.height;
    m_desc = desc;
    
    return true;
}

void Window::Destroy() {
    if (m_handle != nullptr) {
        auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
        if (platform) {
            platform->DestroyWindow(m_handle);
        }
        m_handle = nullptr;
        m_width = 0;
        m_height = 0;
    }
}

bool Window::ShouldClose() const {
    if (m_handle == nullptr) {
        return true;
    }
    
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform) {
        return true;
    }
    
    return platform->ShouldClose(m_handle);
}

void Window::PollEvents() {
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (platform) {
        platform->PollEvents();
        
        // Update window size if changed
        uint32_t newWidth, newHeight;
        platform->GetWindowSize(m_handle, newWidth, newHeight);
        if (newWidth != m_width || newHeight != m_height) {
            m_width = newWidth;
            m_height = newHeight;
        }
    }
}

void Window::GetSize(uint32_t& width, uint32_t& height) const {
    width = m_width;
    height = m_height;
}

void Window::SetSize(uint32_t width, uint32_t height) {
    if (m_handle == nullptr) {
        return;
    }
    
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (platform) {
        platform->SetWindowSize(m_handle, width, height);
        m_width = width;
        m_height = height;
    }
}

} // namespace Engine
