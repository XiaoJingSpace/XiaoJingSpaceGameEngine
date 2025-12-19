#include "Panel.h"
#include "Image.h"
#include "../../Core/GameObject/GameObject.h"

namespace Engine {
namespace Systems {
namespace UI {

Panel::Panel() {
}

Panel::~Panel() {
}

ECS::ComponentTypeId Panel::GetTypeId() const {
    return ECS::GetComponentTypeId<Panel>();
}

void Panel::OnCreate() {
    CanvasRenderer::OnCreate();
    
    // Get or create background image
    backgroundImage_ = GetBackgroundImage();
    
    UpdateBackground();
}

void Panel::OnDestroy() {
    CanvasRenderer::OnDestroy();
}

void Panel::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
}

void Panel::SetColor(const Math::Color& color) {
    color_ = color;
    UpdateBackground();
}

void Panel::UpdateBackground() {
    if (backgroundImage_) {
        backgroundImage_->SetColor(color_);
    }
}

Image* Panel::GetBackgroundImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    // Try to get Image component from this GameObject
    Image* image = gameObject->GetComponent<Image>();
    if (!image) {
        // Try to get from children
        size_t childCount = gameObject->GetChildCount();
        for (size_t i = 0; i < childCount; ++i) {
            auto* child = gameObject->GetChild(i);
            if (child && child->GetName() == "Background") {
                image = child->GetComponent<Image>();
                if (image) break;
            }
        }
    }
    
    return image;
}

void Panel::Render() {
    CanvasRenderer::Render();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
