#include "Slider.h"
#include "Image.h"
#include "RectTransform.h"
#include "../../Core/GameObject/GameObject.h"
#include "EventSystem.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Systems {
namespace UI {

Slider::Slider() {
}

Slider::~Slider() {
}

ECS::ComponentTypeId Slider::GetTypeId() const {
    return ECS::GetComponentTypeId<Slider>();
}

void Slider::OnCreate() {
    CanvasRenderer::OnCreate();
    
    // Register event handler
    EventSystem::GetInstance().RegisterHandler(this);
    
    // Get image components
    backgroundImage_ = GetBackgroundImage();
    fillImage_ = GetFillImage();
    handleImage_ = GetHandleImage();
    
    UpdateVisuals();
}

void Slider::OnDestroy() {
    // Unregister event handler
    EventSystem::GetInstance().UnregisterHandler(this);
    
    CanvasRenderer::OnDestroy();
}

void Slider::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
}

bool Slider::HandleEvent(const UIEventData& event) {
    if (!interactable_) {
        return false;
    }
    
    auto* gameObject = GetGameObject();
    if (!gameObject || event.selectedObject != gameObject) {
        if (isDragging_) {
            isDragging_ = false;
            UpdateVisuals();
        }
        return false;
    }
    
    switch (event.type) {
        case UIEventType::PointerEnter:
            isPointerOver_ = true;
            UpdateVisuals();
            return true;
            
        case UIEventType::PointerExit:
            isPointerOver_ = false;
            if (!isDragging_) {
                UpdateVisuals();
            }
            return true;
            
        case UIEventType::PointerDown:
            if (event.button == 0) { // Left mouse button
                isDragging_ = true;
                // Update value based on pointer position
                // TODO: Get pointer position from event
                UpdateVisuals();
                return true;
            }
            break;
            
        case UIEventType::PointerUp:
            if (event.button == 0) {
                isDragging_ = false;
                UpdateVisuals();
                return true;
            }
            break;
            
        case UIEventType::Drag:
            if (isDragging_) {
                // Update value based on drag position
                // TODO: Get drag position from event
                UpdateVisuals();
                return true;
            }
            break;
            
        default:
            break;
    }
    
    return false;
}

void Slider::SetValue(double value) {
    double clampedValue = std::clamp(value, minValue_, maxValue_);
    
    if (wholeNumbers_) {
        clampedValue = std::round(clampedValue);
    }
    
    if (std::abs(clampedValue - value_) > 1e-6) {
        value_ = clampedValue;
        UpdateVisuals();
        
        if (onValueChangedCallback_) {
            onValueChangedCallback_(value_);
        }
    }
}

double Slider::GetNormalizedValue() const {
    if (std::abs(maxValue_ - minValue_) < 1e-6) {
        return 0.0;
    }
    return (value_ - minValue_) / (maxValue_ - minValue_);
}

void Slider::SetNormalizedValue(double normalized) {
    double clampedNormalized = std::clamp(normalized, 0.0, 1.0);
    double newValue = minValue_ + clampedNormalized * (maxValue_ - minValue_);
    SetValue(newValue);
}

double Slider::ScreenToNormalized(const Math::Vector2d& screenPos) const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return 0.0;
    }
    
    auto* rectTransform = gameObject->GetComponent<RectTransform>();
    if (!rectTransform) {
        return 0.0;
    }
    
    RectTransform::Rect rect = rectTransform->GetRect();
    Math::Vector2d localPos = screenPos - rect.position;
    
    double normalized = 0.0;
    switch (direction_) {
        case Direction::LeftToRight:
            normalized = localPos.x / rect.size.x;
            break;
        case Direction::RightToLeft:
            normalized = 1.0 - (localPos.x / rect.size.x);
            break;
        case Direction::BottomToTop:
            normalized = localPos.y / rect.size.y;
            break;
        case Direction::TopToBottom:
            normalized = 1.0 - (localPos.y / rect.size.y);
            break;
    }
    
    return std::clamp(normalized, 0.0, 1.0);
}

void Slider::UpdateVisuals() {
    double normalized = GetNormalizedValue();
    
    // Update fill image
    if (fillImage_) {
        auto* fillRectTransform = fillImage_->GetGameObject()->GetComponent<RectTransform>();
        if (fillRectTransform) {
            auto* sliderRectTransform = GetGameObject()->GetComponent<RectTransform>();
            if (sliderRectTransform) {
                RectTransform::Rect sliderRect = sliderRectTransform->GetRect();
                
                Math::Vector2d fillSize = sliderRect.size;
                switch (direction_) {
                    case Direction::LeftToRight:
                    case Direction::RightToLeft:
                        fillSize.x *= normalized;
                        break;
                    case Direction::BottomToTop:
                    case Direction::TopToBottom:
                        fillSize.y *= normalized;
                        break;
                }
                
                fillRectTransform->SetSizeDelta(fillSize);
            }
        }
    }
    
    // Update handle image position
    if (handleImage_) {
        auto* handleRectTransform = handleImage_->GetGameObject()->GetComponent<RectTransform>();
        if (handleRectTransform) {
            auto* sliderRectTransform = GetGameObject()->GetComponent<RectTransform>();
            if (sliderRectTransform) {
                RectTransform::Rect sliderRect = sliderRectTransform->GetRect();
                
                Math::Vector2d handlePos;
                switch (direction_) {
                    case Direction::LeftToRight:
                        handlePos.x = sliderRect.size.x * normalized;
                        handlePos.y = sliderRect.size.y * 0.5;
                        break;
                    case Direction::RightToLeft:
                        handlePos.x = sliderRect.size.x * (1.0 - normalized);
                        handlePos.y = sliderRect.size.y * 0.5;
                        break;
                    case Direction::BottomToTop:
                        handlePos.x = sliderRect.size.x * 0.5;
                        handlePos.y = sliderRect.size.y * normalized;
                        break;
                    case Direction::TopToBottom:
                        handlePos.x = sliderRect.size.x * 0.5;
                        handlePos.y = sliderRect.size.y * (1.0 - normalized);
                        break;
                }
                
                handleRectTransform->SetAnchoredPosition(handlePos);
            }
        }
    }
    
    // Update colors
    if (backgroundImage_) {
        backgroundImage_->SetColor(isPointerOver_ ? Math::Color(0.8f, 0.8f, 0.8f, 1.0f) : Math::Color(0.7f, 0.7f, 0.7f, 1.0f));
    }
    
    if (handleImage_) {
        handleImage_->SetColor(isDragging_ ? Math::Color(0.3f, 0.6f, 1.0f, 1.0f) : 
                              (isPointerOver_ ? Math::Color(0.4f, 0.7f, 1.0f, 1.0f) : Math::Color(0.5f, 0.8f, 1.0f, 1.0f)));
    }
}

Image* Slider::GetBackgroundImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    return gameObject->GetComponent<Image>();
}

Image* Slider::GetFillImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    size_t childCount = gameObject->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        auto* child = gameObject->GetChild(i);
        if (child && child->GetName() == "Fill Area") {
            return child->GetComponent<Image>();
        }
    }
    
    return nullptr;
}

Image* Slider::GetHandleImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    size_t childCount = gameObject->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        auto* child = gameObject->GetChild(i);
        if (child && child->GetName() == "Handle") {
            return child->GetComponent<Image>();
        }
    }
    
    return nullptr;
}

void Slider::Render() {
    CanvasRenderer::Render();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
