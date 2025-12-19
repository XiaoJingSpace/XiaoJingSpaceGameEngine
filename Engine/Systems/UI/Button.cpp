#include "Button.h"
#include "Image.h"
#include "../../Core/GameObject/GameObject.h"
#include "EventSystem.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace UI {

Button::Button() {
}

Button::~Button() {
}

ECS::ComponentTypeId Button::GetTypeId() const {
    return ECS::GetComponentTypeId<Button>();
}

void Button::OnCreate() {
    CanvasRenderer::OnCreate();
    
    // Register event handler
    EventSystem::GetInstance().RegisterHandler(this);
}

void Button::OnDestroy() {
    // Unregister event handler
    EventSystem::GetInstance().UnregisterHandler(this);
    
    CanvasRenderer::OnDestroy();
}

void Button::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
    UpdateState();
}

bool Button::HandleEvent(const UIEventData& event) {
    if (!interactable_) {
        return false;
    }
    
    auto* gameObject = GetGameObject();
    if (!gameObject || event.selectedObject != gameObject) {
        return false;
    }
    
    switch (event.type) {
        case UIEventType::PointerEnter:
            isPointerOver_ = true;
            UpdateState();
            return true;
            
        case UIEventType::PointerExit:
            isPointerOver_ = false;
            isPressed_ = false;
            UpdateState();
            return true;
            
        case UIEventType::PointerDown:
            if (event.button == 0) { // Left mouse button
                isPressed_ = true;
                UpdateState();
                return true;
            }
            break;
            
        case UIEventType::PointerUp:
            if (event.button == 0 && isPressed_) {
                isPressed_ = false;
                UpdateState();
                
                // Trigger onClick event
                if (onClickCallback_) {
                    onClickCallback_();
                }
                return true;
            }
            break;
            
        case UIEventType::PointerClick:
            // onClick is handled in PointerUp
            return true;
            
        default:
            break;
    }
    
    return false;
}

void Button::UpdateState() {
    if (!interactable_) {
        state_ = ButtonState::Disabled;
    } else if (isPressed_) {
        state_ = ButtonState::Pressed;
    } else if (isPointerOver_) {
        state_ = ButtonState::Highlighted;
    } else {
        state_ = ButtonState::Normal;
    }
    
    // Update target image color
    Image* targetImage = GetTargetImage();
    if (targetImage) {
        Math::Color targetColor;
        switch (state_) {
            case ButtonState::Normal:
                targetColor = normalColor_;
                break;
            case ButtonState::Highlighted:
                targetColor = highlightedColor_;
                break;
            case ButtonState::Pressed:
                targetColor = pressedColor_;
                break;
            case ButtonState::Disabled:
                targetColor = disabledColor_;
                break;
        }
        targetImage->SetColor(targetColor);
    }
}

Image* Button::GetTargetImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    // Get Image component from this GameObject
    return gameObject->GetComponent<Image>();
}

void Button::Render() {
    CanvasRenderer::Render();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
