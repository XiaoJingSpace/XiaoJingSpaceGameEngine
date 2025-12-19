#pragma once

#include "../../Core/ECS/System.h"
#include "../../Core/ECS/World.h"
#include "../../Renderer/RenderAPI.h"
#include "../../Application/Application.h"
#include <vector>
#include <memory>

namespace Engine {
namespace Systems {
namespace Rendering {

// Forward declarations
class MeshRenderer;
class Camera;
class Light;
class LightingSystem;

/**
 * @brief Render System
 * 
 * Collects MeshRenderer components and renders them with lighting
 */
class RenderSystem : public ECS::System {
public:
    RenderSystem();
    ~RenderSystem() override;
    
    void OnRegister(ECS::World* world) override;
    void OnUnregister() override;
    void Update(double deltaTime) override;
    
    /**
     * @brief Render all meshes
     * Call this from Application::Render()
     */
    void Render();
    
    /**
     * @brief Render all meshes to a specific render target
     * @param renderTarget Target render target (nullptr = use default swap chain)
     */
    void Render(Renderer::IRenderTarget* renderTarget);

private:
    ECS::World* m_world = nullptr;
    Renderer::IRenderAPI* m_renderAPI = nullptr;
    LightingSystem* m_lightingSystem = nullptr;
    
    // Collect renderable objects
    void CollectRenderables(Renderer::IRenderTarget* renderTarget = nullptr);
    
    // Render a single mesh renderer
    void RenderMeshRenderer(MeshRenderer* renderer, Camera* camera, Renderer::IRenderTarget* renderTarget = nullptr);
    
    // Get active camera
    Camera* GetActiveCamera() const;
};

} // namespace Rendering
} // namespace Systems
} // namespace Engine
