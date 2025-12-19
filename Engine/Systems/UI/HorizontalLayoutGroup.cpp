#include "HorizontalLayoutGroup.h"
#include "RectTransform.h"
#include "../../Core/GameObject/GameObject.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace UI {

HorizontalLayoutGroup::HorizontalLayoutGroup() {
}

HorizontalLayoutGroup::~HorizontalLayoutGroup() {
}

ECS::ComponentTypeId HorizontalLayoutGroup::GetTypeId() const {
    return ECS::GetComponentTypeId<HorizontalLayoutGroup>();
}

void HorizontalLayoutGroup::OnCreate() {
    Component::OnCreate();
    SetDirty();
}

void HorizontalLayoutGroup::OnDestroy() {
    Component::OnDestroy();
}

void HorizontalLayoutGroup::CalculateLayout() {
    if (!isDirty_) {
        return;
    }
    
    CalculateLayoutForChildren();
    isDirty_ = false;
}

void HorizontalLayoutGroup::CalculateLayoutForChildren() {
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
    
    // Calculate available width
    double availableWidth = parentRect.size.x - totalSpacing;
    
    // Calculate flexible width per child
    int expandCount = 0;
    double fixedWidth = 0.0;
    
    for (auto* child : children) {
        RectTransform::Rect childRect = child->GetRect();
        if (childForceExpandWidth_) {
            expandCount++;
        } else {
            fixedWidth += childRect.size.x;
        }
    }
    
    double flexibleWidth = std::max(0.0, availableWidth - fixedWidth);
    double widthPerExpand = expandCount > 0 ? flexibleWidth / expandCount : 0.0;
    
    // Position children horizontally
    double currentX = 0.0;
    
    for (size_t i = 0; i < children.size(); ++i) {
        auto* child = children[i];
        RectTransform::Rect childRect = child->GetRect();
        
        // Calculate child width
        double childWidth = childRect.size.x;
        if (childControlWidth_) {
            if (childForceExpandWidth_) {
                childWidth = widthPerExpand;
            }
        }
        
        // Calculate child height
        double childHeight = childRect.size.y;
        if (childControlHeight_) {
            if (childForceExpandHeight_) {
                childHeight = parentRect.size.y;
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
        anchoredPosition.x = currentX + childWidth * 0.5;
        anchoredPosition.y = parentRect.size.y * 0.5;
        child->SetAnchoredPosition(anchoredPosition);
        
        currentX += childWidth + spacing_;
    }
}

RectTransform* HorizontalLayoutGroup::GetRectTransform() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    return gameObject->GetComponent<RectTransform>();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
