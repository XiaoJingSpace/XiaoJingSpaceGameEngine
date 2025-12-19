#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <memory>
#include <string>

// Include Engine headers AFTER standard library
#include "Window.h"
#include "../Renderer/RenderAPI.h"
#include "../UI/Editor/EditorUI.h"
#include "../UI/ImGuiIntegration/ImGuiRenderer.h"
#include "../Core/Scene/Scene.h"
#include "../Systems/Physics/PhysicsWorld.h"
#include "../Scripting/TimeManager.h"
#include "../Scripting/FixedUpdateManager.h"
#include "../Platform/PlatformManager.h"

// Forward declaration for RenderSystem
namespace Engine {
namespace Systems {
namespace Rendering {
    class RenderSystem;
}
}
}

namespace Engine {

/**
 * @brief Main Application class
 * 
 * Manages application lifecycle and integrates all subsystems.
 */
class Application {
public:
    Application();
    ~Application();
    
    /**
     * @brief Initialize the application
     * @return true if successful
     */
    bool Initialize();
    
    /**
     * @brief Run the main loop
     */
    void Run();
    
    /**
     * @brief Shutdown the application
     */
    void Shutdown();
    
    /**
     * @brief Get singleton instance
     */
    static Application& Get();
    
    /**
     * @brief Get window
     */
    Window& GetWindow() { return *m_window; }
    
    /**
     * @brief Get render API
     */
    Renderer::IRenderAPI* GetRenderAPI() { return m_renderAPI.get(); }
    
    /**
     * @brief Get editor UI
     */
    UI::EditorUI* GetEditorUI() { return m_editorUI.get(); }
    
    /**
     * @brief Get current scene
     */
    Scene* GetScene() { return m_scene.get(); }
    
    /**
     * @brief Set current scene
     */
    void SetScene(std::unique_ptr<Scene> scene);
    
    /**
     * @brief Get physics world
     */
    Systems::Physics::PhysicsWorld* GetPhysicsWorld() { return m_physicsWorld.get(); }
    
    /**
     * @brief Get swap chain handle
     */
    void* GetSwapChainHandle() const { return m_swapChain; }
    
    /**
     * @brief Get RenderSystem from scene's ECS world
     */
    Systems::Rendering::RenderSystem* GetRenderSystem();

private:
    void InitializeSubsystems();
    void InitializeScripting();
    void MainLoop();
    void Update(float deltaTime);
    void Render();
    void HandleEvents();
    
    // Subsystems
    std::unique_ptr<Window> m_window;
    std::unique_ptr<Renderer::IRenderAPI> m_renderAPI;
    std::unique_ptr<UI::ImGuiRenderer> m_imguiRenderer;
    std::unique_ptr<UI::EditorUI> m_editorUI;
    std::unique_ptr<Scene> m_scene;
    std::unique_ptr<Systems::Physics::PhysicsWorld> m_physicsWorld;
    
    // State
    bool m_running = false;
    bool m_initialized = false;
    
    // Timing
    double m_lastTime = 0.0;
    double m_startTime = 0.0;
    
    // Render backend
    Renderer::RenderBackend m_renderBackend = Renderer::RenderBackend::OpenGL;
    
    // Swap chain handle
    void* m_swapChain = nullptr;
};

} // namespace Engine
