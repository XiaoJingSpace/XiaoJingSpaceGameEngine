#include "ScrollView.h"
#include "RectTransform.h"
#include "Image.h"
#include "../../Core/GameObject/GameObject.h"
#include "EventSystem.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Systems {
namespace UI {

ScrollView::ScrollView() {
}

ScrollView::~ScrollView() {
}

ECS::ComponentTypeId ScrollView::GetTypeId() const {
    return ECS::GetComponentTypeId<ScrollView>();
}

void ScrollView::OnCreate() {
    CanvasRenderer::OnCreate();
    
    // Register event handler
    EventSystem::GetInstance().RegisterHandler(this);
    
    // Get UI components
    viewportRectTransform_ = GetViewportRectTransform();
    contentRectTransform_ = GetContentRectTransform();
    backgroundImage_ = GetBackgroundImage();
    
    UpdateScrollPosition();
}

void ScrollView::OnDestroy() {
    // Unregister event handler
    EventSystem::GetInstance().UnregisterHandler(this);
    
    CanvasRenderer::OnDestroy();
}

void ScrollView::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
}

bool ScrollView::HandleEvent(const UIEventData& event) {
    if (!interactable_) {
        return false;
    }
    
    auto* gameObject = GetGameObject();
    if (!gameObject || event.selectedObject != gameObject) {
        if (isDragging_) {
            isDragging_ = false;
        }
        return false;
    }
    
    switch (event.type) {
        case UIEventType::PointerEnter:
            isPointerOver_ = true;
            return true;
            
        case UIEventType::PointerExit:
            isPointerOver_ = false;
            if (!isDragging_) {
                // Stop dragging if pointer exits
                isDragging_ = false;
            }
            return true;
            
        case UIEventType::PointerDown:
            if (event.button == 0) { // Left mouse button
                isDragging_ = true;
                dragStartPosition_ = event.position;
                dragStartScrollPosition_ = scrollPosition_;
                return true;
            }
            break;
            
        case UIEventType::PointerUp:
            if (event.button == 0) {
                isDragging_ = false;
                return true;
            }
            break;
            
        case UIEventType::PointerDrag:
            if (isDragging_) {
                Math::Vector2d delta = event.delta;
                
                // Invert Y for scrolling (screen Y increases downward, but scroll Y increases upward)
                Math::Vector2d scrollDelta(-delta.x, delta.y);
                
                if (scrollDirection_ == ScrollDirection::Vertical || scrollDirection_ == ScrollDirection::Both) {
                    scrollPosition_.y += scrollDelta.y;
                }
                if (scrollDirection_ == ScrollDirection::Horizontal || scrollDirection_ == ScrollDirection::Both) {
                    scrollPosition_.x += scrollDelta.x;
                }
                
                ClampScrollPosition();
                UpdateScrollPosition();
                return true;
            }
            break;
            
        case UIEventType::PointerScroll:
            if (scrollDirection_ == ScrollDirection::Vertical || scrollDirection_ == ScrollDirection::Both) {
                scrollPosition_.y += event.delta.y * 20.0; // Scroll speed multiplier
            }
            if (scrollDirection_ == ScrollDirection::Horizontal || scrollDirection_ == ScrollDirection::Both) {
                scrollPosition_.x += event.delta.x * 20.0;
            }
            
            ClampScrollPosition();
            UpdateScrollPosition();
            return true;
            
        default:
            break;
    }
    
    return false;
}

void ScrollView::SetScrollPosition(const Math::Vector2d& position) {
    scrollPosition_ = position;
    ClampScrollPosition();
    UpdateScrollPosition();
}

void ScrollView::UpdateScrollPosition() {
    if (!contentRectTransform_) {
        return;
    }
    
    // Update content position based on scroll position
    Math::Vector2d anchoredPosition = contentRectTransform_->GetAnchoredPosition();
    
    if (scrollDirection_ == ScrollDirection::Vertical || scrollDirection_ == ScrollDirection::Both) {
        anchoredPosition.y = scrollPosition_.y;
    }
    if (scrollDirection_ == ScrollDirection::Horizontal || scrollDirection_ == ScrollDirection::Both) {
        anchoredPosition.x = -scrollPosition_.x; // Invert X for horizontal scrolling
    }
    
    contentRectTransform_->SetAnchoredPosition(anchoredPosition);
}

void ScrollView::ClampScrollPosition() {
    if (!viewportRectTransform_ || !contentRectTransform_) {
        return;
    }
    
    RectTransform::Rect viewportRect = viewportRectTransform_->GetRect();
    RectTransform::Rect contentRect = contentRectTransform_->GetRect();
    
    // Calculate max scroll position
    double maxScrollX = std::max(0.0, contentRect.size.x - viewportRect.size.x);
    double maxScrollY = std::max(0.0, contentRect.size.y - viewportRect.size.y);
    
    // Clamp scroll position
    if (scrollDirection_ == ScrollDirection::Horizontal || scrollDirection_ == ScrollDirection::Both) {
        scrollPosition_.x = std::clamp(scrollPosition_.x, 0.0, maxScrollX);
    }
    if (scrollDirection_ == ScrollDirection::Vertical || scrollDirection_ == ScrollDirection::Both) {
        scrollPosition_.y = std::clamp(scrollPosition_.y, 0.0, maxScrollY);
    }
}

RectTransform* ScrollView::GetViewportRectTransform() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    size_t childCount = gameObject->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        auto* child = gameObject->GetChild(i);
        if (child && child->GetName() == "Viewport") {
            return child->GetComponent<RectTransform>();
        }
    }
    
    return nullptr;
}

RectTransform* ScrollView::GetContentRectTransform() const {
    auto* viewport = GetViewportRectTransform();
    if (!viewport || !viewport->GetGameObject()) {
        return nullptr;
    }
    
    size_t childCount = viewport->GetGameObject()->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        auto* child = viewport->GetGameObject()->GetChild(i);
        if (child && child->GetName() == "Content") {
            return child->GetComponent<RectTransform>();
        }
    }
    
    return nullptr;
}

Image* ScrollView::GetBackgroundImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    return gameObject->GetComponent<Image>();
}

void ScrollView::Render() {
    CanvasRenderer::Render();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
