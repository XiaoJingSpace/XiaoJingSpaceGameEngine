#include "UIRenderSystem.h"
#include "CanvasRenderer.h"
#include "Canvas.h"
#include "RectTransform.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/ECS/World.h"
#include "../../Application/Application.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace UI {

UIRenderSystem::UIRenderSystem() {
}

UIRenderSystem::~UIRenderSystem() {
}

void UIRenderSystem::OnRegister(ECS::World* world) {
    System::OnRegister(world);
    m_world = world;
    
    // Get RenderAPI from Application
    try {
        auto& app = Application::Get();
        m_renderAPI = app.GetRenderAPI();
    } catch (...) {
        m_renderAPI = nullptr;
    }
}

void UIRenderSystem::OnUnregister() {
    m_world = nullptr;
    m_renderAPI = nullptr;
    System::OnUnregister();
}

void UIRenderSystem::Update(double deltaTime) {
    // UI rendering happens in Render() method, not Update()
    // Update is called by ECS World, but we'll render in Application::Render()
}

void UIRenderSystem::Render() {
    if (!m_world || !m_renderAPI) {
        return;
    }
    
    // Collect all CanvasRenderer components
    CollectRenderers();
    
    // Sort by sorting order
    SortRenderQueue();
    
    // Render each entry
    for (const auto& entry : m_renderQueue) {
        RenderCanvasRenderer(entry);
    }
    
    // Clear render queue for next frame
    m_renderQueue.clear();
}

void UIRenderSystem::CollectRenderers() {
    if (!m_world) {
        return;
    }
    
    // Query all entities with CanvasRenderer component
    // Note: This is a simplified implementation
    // In a full ECS system, we'd use proper component queries
    
    // For now, we'll iterate through all GameObjects in the scene
    // This is not optimal but works for the current architecture
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return;
    }
    
    const auto& allGameObjects = scene->GetAllGameObjects();
    for (auto* gameObject : allGameObjects) {
        if (!gameObject || !gameObject->IsActive()) {
            continue;
        }
        
        auto* canvasRenderer = gameObject->GetComponent<CanvasRenderer>();
        if (!canvasRenderer) {
            continue;
        }
        
        // Get Canvas component (for sorting order)
        auto* canvas = gameObject->GetComponent<Canvas>();
        int sortingOrder = canvas ? canvas->GetSortingOrder() : 0;
        
        // Get transform matrix
        auto* rectTransform = gameObject->GetComponent<RectTransform>();
        Math::Matrix4d transform = Math::Matrix4d::identity;
        if (rectTransform) {
            transform = rectTransform->GetLocalToWorldMatrix();
        } else {
            auto* transformComp = gameObject->GetTransform();
            if (transformComp) {
                transform = transformComp->GetLocalToWorldMatrix();
            }
        }
        
        UIRenderEntry entry;
        entry.renderer = canvasRenderer;
        entry.sortingOrder = sortingOrder;
        entry.transform = transform;
        
        m_renderQueue.push_back(entry);
    }
}

void UIRenderSystem::SortRenderQueue() {
    std::sort(m_renderQueue.begin(), m_renderQueue.end(),
        [](const UIRenderEntry& a, const UIRenderEntry& b) {
            return a.sortingOrder < b.sortingOrder;
        });
}

void UIRenderSystem::RenderCanvasRenderer(const UIRenderEntry& entry) {
    if (!entry.renderer) {
        return;
    }
    
    // Call CanvasRenderer's Render method
    // The actual rendering submission will be handled by CanvasRenderer
    // or we can submit directly here using RenderAPI
    entry.renderer->Render();
    
    // Note: Full implementation would:
    // 1. Get triangles from CanvasRenderer
    // 2. Transform vertices using entry.transform
    // 3. Create vertex buffer
    // 4. Submit draw command via RenderAPI
    // 5. Batch multiple renderers together by material/texture
}

} // namespace UI
} // namespace Systems
} // namespace Engine
