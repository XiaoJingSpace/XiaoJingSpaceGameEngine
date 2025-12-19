#pragma once

#include "../../Core/ECS/System.h"
#include "../../Core/ECS/World.h"
#include "../../Renderer/RenderAPI.h"
#include "../../Application/Application.h"
#include <vector>
#include <memory>

namespace Engine {
namespace Systems {
namespace UI {

/**
 * @brief UI Render System
 * 
 * Collects and batches UI elements from CanvasRenderer components for rendering
 */
class UIRenderSystem : public ECS::System {
public:
    UIRenderSystem();
    ~UIRenderSystem() override;
    
    void OnRegister(ECS::World* world) override;
    void OnUnregister() override;
    void Update(double deltaTime) override;
    
    /**
     * @brief Render all UI elements
     * Call this after scene rendering, before ImGui rendering
     */
    void Render();

private:
    ECS::World* m_world = nullptr;
    Renderer::IRenderAPI* m_renderAPI = nullptr;
    
    // UI render queue entry
    struct UIRenderEntry {
        CanvasRenderer* renderer;
        int sortingOrder;
        Math::Matrix4d transform;
    };
    
    std::vector<UIRenderEntry> m_renderQueue;
    
    /**
     * @brief Collect all CanvasRenderer components
     */
    void CollectRenderers();
    
    /**
     * @brief Sort render queue by sorting order
     */
    void SortRenderQueue();
    
    /**
     * @brief Render a single CanvasRenderer
     */
    void RenderCanvasRenderer(const UIRenderEntry& entry);
};

} // namespace UI
} // namespace Systems
} // namespace Engine
