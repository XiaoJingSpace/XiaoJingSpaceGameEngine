#include "Image.h"
#include "../../Core/GameObject/GameObject.h"
#include "RectTransform.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Systems {
namespace UI {

Image::Image() {
}

Image::~Image() {
}

ECS::ComponentTypeId Image::GetTypeId() const {
    return ECS::GetComponentTypeId<Image>();
}

void Image::OnCreate() {
    CanvasRenderer::OnCreate();
}

void Image::OnDestroy() {
    CanvasRenderer::OnDestroy();
}

void Image::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
}

void Image::Render() {
    if (!GetGameObject()) {
        return;
    }
    
    // Get RectTransform
    RectTransform* rectTransform = GetGameObject()->GetComponent<RectTransform>();
    if (!rectTransform) {
        return;
    }
    
    // Set renderer color
    SetColor(color_);
    
    // Render based on type
    switch (type_) {
        case Type::Simple:
            RenderSimple();
            break;
        case Type::Sliced:
            RenderSliced();
            break;
        case Type::Tiled:
            RenderTiled();
            break;
        case Type::Filled:
            RenderFilled();
            break;
    }
    
    CanvasRenderer::Render();
}

void Image::RenderSimple() {
    // Clear previous triangles
    Clear();
    
    // Get rect from RectTransform
    RectTransform* rectTransform = GetGameObject()->GetComponent<RectTransform>();
    if (!rectTransform) {
        return;
    }
    
    RectTransform::Rect rect = rectTransform->GetRect();
    Math::Vector2d rectSize = rect.size;
    Math::Vector2d pivot = rectTransform->GetPivot();
    
    // Calculate corners relative to pivot
    Math::Vector2d min(-rectSize.x * pivot.x, -rectSize.y * pivot.y);
    Math::Vector2d max(rectSize.x * (1.0 - pivot.x), rectSize.y * (1.0 - pivot.y));
    
    // Create two triangles for a quad
    // Triangle 1: bottom-left, top-left, top-right
    AddTriangle(
        Math::Vector2d(min.x, min.y),  // Bottom-left
        Math::Vector2d(min.x, max.y),  // Top-left
        Math::Vector2d(max.x, max.y)   // Top-right
    );
    
    // Triangle 2: bottom-left, top-right, bottom-right
    AddTriangle(
        Math::Vector2d(min.x, min.y),  // Bottom-left
        Math::Vector2d(max.x, max.y),  // Top-right
        Math::Vector2d(max.x, min.y)   // Bottom-right
    );
}

void Image::RenderSliced() {
    // TODO: Render sliced image (9-slice)
    // Split rect into 9 parts
    // Render corners and edges separately
}

void Image::RenderTiled() {
    // TODO: Render tiled image
    // Repeat sprite across rect
}

void Image::RenderFilled() {
    // TODO: Render filled image
    // Render partial sprite based on fillAmount and fillMethod
}

} // namespace UI
} // namespace Systems
} // namespace Engine
