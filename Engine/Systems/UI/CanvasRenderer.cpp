#include "CanvasRenderer.h"
#include "../../Core/GameObject/GameObject.h"
#include "RectTransform.h"
#include "../../Renderer/RenderAPI.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace UI {

CanvasRenderer::CanvasRenderer() {
}

CanvasRenderer::~CanvasRenderer() {
}

ECS::ComponentTypeId CanvasRenderer::GetTypeId() const {
    return ECS::GetComponentTypeId<CanvasRenderer>();
}

void CanvasRenderer::OnCreate() {
}

void CanvasRenderer::OnDestroy() {
}

void CanvasRenderer::Update(double deltaTime) {
}

void CanvasRenderer::AddTriangle(const Math::Vector2d& v0, const Math::Vector2d& v1, const Math::Vector2d& v2) {
    Triangle tri;
    tri.v0 = v0;
    tri.v1 = v1;
    tri.v2 = v2;
    triangles_.push_back(tri);
}

void CanvasRenderer::Clear() {
    triangles_.clear();
}

void CanvasRenderer::Render() {
    if (cull_ || triangles_.empty()) {
        return;
    }
    
    RenderTriangles();
}

void CanvasRenderer::RenderTriangles() {
    if (triangles_.empty()) {
        return;
    }
    
    // Get RectTransform component
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return;
    }
    
    auto* rectTransform = gameObject->GetComponent<RectTransform>();
    if (!rectTransform) {
        return;
    }
    
    // Get local to world matrix
    Math::Matrix4d localToWorld = rectTransform->GetLocalToWorldMatrix();
    
    // Transform triangles from local space to world space
    // For UI rendering, we typically render in screen space
    // The actual rendering submission will be handled by a UI rendering system
    // that collects all CanvasRenderer triangles and batches them together
    
    // Note: Actual rendering submission requires:
    // 1. Access to RenderAPI instance
    // 2. UI-specific shader pipeline
    // 3. Vertex buffer creation and management
    // 4. Command buffer recording
    // 
    // This is typically handled by a UIRenderSystem that:
    // - Collects triangles from all CanvasRenderer components
    // - Batches them by material/texture
    // - Creates vertex buffers
    // - Submits draw commands via RenderAPI
    //
    // For now, we prepare the transformed vertices here.
    // The actual rendering will be implemented when UIRenderSystem is created.
    
    // Transform vertices (store in a temporary buffer for now)
    // In a full implementation, these would be submitted to a UI render queue
    for (const auto& tri : triangles_) {
        // Transform each vertex
        Math::Vector3d v0World = localToWorld * Math::Vector3d(tri.v0.x, tri.v0.y, 0.0);
        Math::Vector3d v1World = localToWorld * Math::Vector3d(tri.v1.x, tri.v1.y, 0.0);
        Math::Vector3d v2World = localToWorld * Math::Vector3d(tri.v2.x, tri.v2.y, 0.0);
        
        // Convert to screen space (if needed)
        // Screen space conversion typically happens in the vertex shader
        // For now, we just prepare the world space vertices
        
        // TODO: Submit to UI render queue with:
        // - Transformed vertices (v0World, v1World, v2World)
        // - Color (color_)
        // - Material (material_)
        // - Depth/sorting order
    }
}

} // namespace UI
} // namespace Systems
} // namespace Engine
