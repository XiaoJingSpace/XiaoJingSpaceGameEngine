#include "Toggle.h"
#include "Image.h"
#include "../../Core/GameObject/GameObject.h"
#include "EventSystem.h"

namespace Engine {
namespace Systems {
namespace UI {

Toggle::Toggle() {
}

Toggle::~Toggle() {
}

ECS::ComponentTypeId Toggle::GetTypeId() const {
    return ECS::GetComponentTypeId<Toggle>();
}

void Toggle::OnCreate() {
    CanvasRenderer::OnCreate();
    
    // Register event handler
    EventSystem::GetInstance().RegisterHandler(this);
    
    // Get image components
    backgroundImage_ = GetBackgroundImage();
    checkmarkImage_ = GetCheckmarkImage();
    
    UpdateVisuals();
}

void Toggle::OnDestroy() {
    // Unregister event handler
    EventSystem::GetInstance().UnregisterHandler(this);
    
    CanvasRenderer::OnDestroy();
}

void Toggle::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
}

bool Toggle::HandleEvent(const UIEventData& event) {
    if (!interactable_) {
        return false;
    }
    
    auto* gameObject = GetGameObject();
    if (!gameObject || event.selectedObject != gameObject) {
        isPointerOver_ = false;
        UpdateVisuals();
        return false;
    }
    
    switch (event.type) {
        case UIEventType::PointerEnter:
            isPointerOver_ = true;
            UpdateVisuals();
            return true;
            
        case UIEventType::PointerExit:
            isPointerOver_ = false;
            UpdateVisuals();
            return true;
            
        case UIEventType::PointerClick:
            SetIsOn(!isOn_);
            return true;
            
        default:
            break;
    }
    
    return false;
}

void Toggle::SetIsOn(bool on) {
    if (isOn_ != on) {
        isOn_ = on;
        UpdateVisuals();
        
        if (onValueChangedCallback_) {
            onValueChangedCallback_(isOn_);
        }
    }
}

void Toggle::UpdateVisuals() {
    // Update checkmark visibility
    if (checkmarkImage_ && checkmarkImage_->GetGameObject()) {
        checkmarkImage_->GetGameObject()->SetActive(isOn_);
    }
    
    // Update background color
    if (backgroundImage_) {
        if (!interactable_) {
            backgroundImage_->SetColor(Math::Color(0.5f, 0.5f, 0.5f, 1.0f));
        } else if (isPointerOver_) {
            backgroundImage_->SetColor(isOn_ ? Math::Color(0.2f, 0.7f, 0.2f, 1.0f) : Math::Color(0.6f, 0.6f, 0.6f, 1.0f));
        } else {
            backgroundImage_->SetColor(isOn_ ? Math::Color(0.2f, 0.6f, 0.2f, 1.0f) : Math::Color(0.5f, 0.5f, 0.5f, 1.0f));
        }
    }
    
    // Update checkmark color
    if (checkmarkImage_) {
        checkmarkImage_->SetColor(Math::Color::white());
    }
}

Image* Toggle::GetBackgroundImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    return gameObject->GetComponent<Image>();
}

Image* Toggle::GetCheckmarkImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    size_t childCount = gameObject->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        auto* child = gameObject->GetChild(i);
        if (child && child->GetName() == "Checkmark") {
            return child->GetComponent<Image>();
        }
    }
    
    return nullptr;
}

void Toggle::Render() {
    CanvasRenderer::Render();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
