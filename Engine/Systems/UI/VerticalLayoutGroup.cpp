#include "VerticalLayoutGroup.h"
#include "RectTransform.h"
#include "../../Core/GameObject/GameObject.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace UI {

VerticalLayoutGroup::VerticalLayoutGroup() {
}

VerticalLayoutGroup::~VerticalLayoutGroup() {
}

ECS::ComponentTypeId VerticalLayoutGroup::GetTypeId() const {
    return ECS::GetComponentTypeId<VerticalLayoutGroup>();
}

void VerticalLayoutGroup::OnCreate() {
    Component::OnCreate();
    SetDirty();
}

void VerticalLayoutGroup::OnDestroy() {
    Component::OnDestroy();
}

void VerticalLayoutGroup::CalculateLayout() {
    if (!isDirty_) {
        return;
    }
    
    CalculateLayoutForChildren();
    isDirty_ = false;
}

void VerticalLayoutGroup::CalculateLayoutForChildren() {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return;
    }
    
    RectTransform* rectTransform = GetRectTransform();
    if (!rectTransform) {
        return;
    }
    
    RectTransform::Rect parentRect = rectTransform->GetRect();
    
    // Collect child RectTransforms
    std::vector<RectTransform*> children;
    size_t childCount = gameObject->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        auto* child = gameObject->GetChild(i);
        if (child && child->IsActive()) {
            auto* childRectTransform = child->GetComponent<RectTransform>();
            if (childRectTransform) {
                children.push_back(childRectTransform);
            }
        }
    }
    
    if (children.empty()) {
        return;
    }
    
    // Calculate total spacing
    double totalSpacing = spacing_ * (children.size() - 1);
    
    // Calculate available height
    double availableHeight = parentRect.size.y - totalSpacing;
    
    // Calculate flexible height per child
    int expandCount = 0;
    double fixedHeight = 0.0;
    
    for (auto* child : children) {
        RectTransform::Rect childRect = child->GetRect();
        if (childForceExpandHeight_) {
            expandCount++;
        } else {
            fixedHeight += childRect.size.y;
        }
    }
    
    double flexibleHeight = std::max(0.0, availableHeight - fixedHeight);
    double heightPerExpand = expandCount > 0 ? flexibleHeight / expandCount : 0.0;
    
    // Position children vertically
    double currentY = parentRect.size.y; // Start from top
    
    for (size_t i = 0; i < children.size(); ++i) {
        auto* child = children[i];
        RectTransform::Rect childRect = child->GetRect();
        
        // Calculate child width
        double childWidth = childRect.size.x;
        if (childControlWidth_) {
            if (childForceExpandWidth_) {
                childWidth = parentRect.size.x;
            }
        }
        
        // Calculate child height
        double childHeight = childRect.size.y;
        if (childControlHeight_) {
            if (childForceExpandHeight_) {
                childHeight = heightPerExpand;
            }
        }
        
        // Set child size (update sizeDelta to achieve desired size)
        if (childControlWidth_ || childControlHeight_) {
            RectTransform::Rect currentRect = child->GetRect();
            Math::Vector2d currentSize = currentRect.size;
            Math::Vector2d sizeDelta = child->GetSizeDelta();
            
            // Calculate new sizeDelta
            Math::Vector2d newSizeDelta = sizeDelta;
            if (childControlWidth_) {
                newSizeDelta.x = childWidth - (currentSize.x - sizeDelta.x);
            }
            if (childControlHeight_) {
                newSizeDelta.y = childHeight - (currentSize.y - sizeDelta.y);
            }
            
            child->SetSizeDelta(newSizeDelta);
        }
        
        // Set child position
        Math::Vector2d anchoredPosition;
        anchoredPosition.x = parentRect.size.x * 0.5;
        anchoredPosition.y = currentY - childHeight * 0.5;
        child->SetAnchoredPosition(anchoredPosition);
        
        currentY -= childHeight + spacing_;
    }
}

RectTransform* VerticalLayoutGroup::GetRectTransform() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    return gameObject->GetComponent<RectTransform>();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
