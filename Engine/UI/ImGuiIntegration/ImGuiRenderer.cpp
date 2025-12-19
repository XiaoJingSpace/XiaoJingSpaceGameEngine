#include "ImGuiRenderer.h"
#include "../../Renderer/RenderAPI.h"
#include "../../Renderer/OpenGL/OpenGLRenderAPI.h"
#include "../../Platform/PlatformManager.h"
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_win32.h>
#include <iostream>

namespace Engine {
namespace UI {

ImGuiRenderer::ImGuiRenderer() {
}

ImGuiRenderer::~ImGuiRenderer() {
    Shutdown();
}

bool ImGuiRenderer::Initialize(Renderer::IRenderAPI* renderAPI, void* windowHandle) {
    if (m_initialized) {
        return true;
    }
    
    if (!renderAPI || !windowHandle) {
        std::cerr << "ImGuiRenderer: Invalid render API or window handle" << std::endl;
        return false;
    }
    
    m_renderAPI = renderAPI;
    m_backend = renderAPI->GetBackend();
    m_windowHandle = windowHandle;
    
    // Setup ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    
    // Setup style
    ImGui::StyleColorsDark();
    
    // Initialize platform/renderer bindings based on backend
    switch (m_backend) {
        case Renderer::RenderBackend::OpenGL:
            InitializeForOpenGL(renderAPI, windowHandle);
            break;
        case Renderer::RenderBackend::Vulkan:
        case Renderer::RenderBackend::DirectX11:
        case Renderer::RenderBackend::DirectX12:
            std::cerr << "ImGuiRenderer: Backend not yet supported: " << static_cast<int>(m_backend) << std::endl;
            return false;
        default:
            std::cerr << "ImGuiRenderer: Unknown render backend" << std::endl;
            return false;
    }
    
    // Update display size
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (platform) {
        uint32_t width, height;
        platform->GetWindowSize(static_cast<Platform::WindowHandle>(windowHandle), width, height);
        UpdateDisplaySize(width, height);
    }
    
    m_initialized = true;
    std::cout << "ImGuiRenderer initialized successfully" << std::endl;
    
    return true;
}

void ImGuiRenderer::InitializeForOpenGL(Renderer::IRenderAPI* renderAPI, void* windowHandle) {
    // Initialize ImGui OpenGL3 backend
    // Setup platform bindings (Win32)
#ifdef _WIN32
    ImGui_ImplWin32_Init(windowHandle);
#elif defined(__APPLE__)
    // macOS: Use Cocoa backend if available
    // ImGui_ImplOSX_Init();
#elif defined(__linux__)
    // Linux: Use X11 or Wayland backend if available
    // ImGui_ImplX11_Init(...);
#endif
    
    // Setup renderer bindings (OpenGL3)
    // We need to specify the GLSL version
    // Use GLSL 330 for OpenGL 3.3+, or adjust based on your OpenGL version
    const char* glsl_version = "#version 330";
    ImGui_ImplOpenGL3_Init(glsl_version);
}

void ImGuiRenderer::Shutdown() {
    if (!m_initialized) {
        return;
    }
    
    switch (m_backend) {
        case Renderer::RenderBackend::OpenGL:
            ShutdownForOpenGL();
            break;
        default:
            break;
    }
    
    ImGui::DestroyContext();
    
    m_renderAPI = nullptr;
    m_windowHandle = nullptr;
    m_initialized = false;
}

void ImGuiRenderer::ShutdownForOpenGL() {
    ImGui_ImplOpenGL3_Shutdown();
#ifdef _WIN32
    ImGui_ImplWin32_Shutdown();
#endif
}

void ImGuiRenderer::NewFrame() {
    if (!m_initialized) {
        return;
    }
    
    switch (m_backend) {
        case Renderer::RenderBackend::OpenGL:
            ImGui_ImplOpenGL3_NewFrame();
#ifdef _WIN32
            ImGui_ImplWin32_NewFrame();
#endif
            break;
        default:
            break;
    }
    
    ImGui::NewFrame();
}

void ImGuiRenderer::Render() {
    if (!m_initialized) {
        return;
    }
    
    ImGui::Render();
    ImDrawData* drawData = ImGui::GetDrawData();
    
    if (!drawData) {
        return;
    }
    
    switch (m_backend) {
        case Renderer::RenderBackend::OpenGL:
            RenderForOpenGL();
            break;
        default:
            break;
    }
}

void ImGuiRenderer::RenderForOpenGL() {
    ImDrawData* drawData = ImGui::GetDrawData();
    ImGui_ImplOpenGL3_RenderDrawData(drawData);
}

void ImGuiRenderer::HandleMouseButton(int button, bool pressed) {
    if (!m_initialized) {
        return;
    }
    
    ImGuiIO& io = ImGui::GetIO();
    io.AddMouseButtonEvent(button, pressed);
}

void ImGuiRenderer::HandleMouseMove(double x, double y) {
    if (!m_initialized) {
        return;
    }
    
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(static_cast<float>(x), static_cast<float>(y));
}

void ImGuiRenderer::HandleMouseScroll(double xoffset, double yoffset) {
    if (!m_initialized) {
        return;
    }
    
    ImGuiIO& io = ImGui::GetIO();
    io.AddMouseWheelEvent(static_cast<float>(xoffset), static_cast<float>(yoffset));
}

void ImGuiRenderer::HandleKey(int key, bool pressed) {
    if (!m_initialized) {
        return;
    }
    
    ImGuiIO& io = ImGui::GetIO();
    io.AddKeyEvent(static_cast<ImGuiKey>(key), pressed);
}

void ImGuiRenderer::HandleChar(unsigned int codepoint) {
    if (!m_initialized) {
        return;
    }
    
    ImGuiIO& io = ImGui::GetIO();
    io.AddInputCharacter(codepoint);
}

void ImGuiRenderer::UpdateDisplaySize(uint32_t width, uint32_t height) {
    if (!m_initialized) {
        return;
    }
    
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
}

} // namespace UI
} // namespace Engine
