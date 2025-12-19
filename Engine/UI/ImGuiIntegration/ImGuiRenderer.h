#pragma once

#include "../Renderer/RenderAPI.h"
#include <imgui.h>
#include <memory>

namespace Engine {
namespace UI {

/**
 * @brief ImGui renderer integration
 * 
 * Handles ImGui initialization, rendering, and input events.
 * Supports multiple render backends (OpenGL, Vulkan, DirectX).
 */
class ImGuiRenderer {
public:
    ImGuiRenderer();
    ~ImGuiRenderer();
    
    /**
     * @brief Initialize ImGui with render backend
     * @param renderAPI Render API instance
     * @param windowHandle Native window handle
     * @return true if successful
     */
    bool Initialize(Renderer::IRenderAPI* renderAPI, void* windowHandle);
    
    /**
     * @brief Shutdown ImGui
     */
    void Shutdown();
    
    /**
     * @brief Begin new ImGui frame
     * Call this before rendering ImGui content
     */
    void NewFrame();
    
    /**
     * @brief Render ImGui draw data
     * Call this after ImGui::Render()
     */
    void Render();
    
    /**
     * @brief Handle mouse button event
     */
    void HandleMouseButton(int button, bool pressed);
    
    /**
     * @brief Handle mouse move event
     */
    void HandleMouseMove(double x, double y);
    
    /**
     * @brief Handle mouse scroll event
     */
    void HandleMouseScroll(double xoffset, double yoffset);
    
    /**
     * @brief Handle keyboard key event
     */
    void HandleKey(int key, bool pressed);
    
    /**
     * @brief Handle character input event
     */
    void HandleChar(unsigned int codepoint);
    
    /**
     * @brief Update display size
     */
    void UpdateDisplaySize(uint32_t width, uint32_t height);

private:
    void InitializeForOpenGL(Renderer::IRenderAPI* renderAPI, void* windowHandle);
    void RenderForOpenGL();
    void ShutdownForOpenGL();
    
    Renderer::IRenderAPI* m_renderAPI = nullptr;
    Renderer::RenderBackend m_backend = Renderer::RenderBackend::OpenGL;
    void* m_windowHandle = nullptr;
    bool m_initialized = false;
    
    // OpenGL specific resources
    uint32_t m_fontTexture = 0;
    uint32_t m_shaderProgram = 0;
    uint32_t m_vertexBuffer = 0;
    uint32_t m_indexBuffer = 0;
    uint32_t m_vao = 0;
    int m_attribLocationTex = 0;
    int m_attribLocationProjMtx = 0;
    int m_attribLocationPosition = 0;
    int m_attribLocationUV = 0;
    int m_attribLocationColor = 0;
};

} // namespace UI
} // namespace Engine
