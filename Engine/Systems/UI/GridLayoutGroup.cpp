#include "GridLayoutGroup.h"
#include "RectTransform.h"
#include "../../Core/GameObject/GameObject.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Systems {
namespace UI {

GridLayoutGroup::GridLayoutGroup() {
}

GridLayoutGroup::~GridLayoutGroup() {
}

ECS::ComponentTypeId GridLayoutGroup::GetTypeId() const {
    return ECS::GetComponentTypeId<GridLayoutGroup>();
}

void GridLayoutGroup::OnCreate() {
    Component::OnCreate();
    SetDirty();
}

void GridLayoutGroup::OnDestroy() {
    Component::OnDestroy();
}

void GridLayoutGroup::CalculateLayout() {
    if (!isDirty_) {
        return;
    }
    
    CalculateLayoutForChildren();
    isDirty_ = false;
}

void GridLayoutGroup::CalculateLayoutForChildren() {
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
    
    // Calculate grid dimensions
    int rows = 0, cols = 0;
    CalculateGridDimensions(static_cast<int>(children.size()), rows, cols);
    
    // Calculate start position based on corner
    Math::Vector2d startPos;
    switch (startCorner_) {
        case Corner::UpperLeft:
            startPos.x = cellSize_.x * 0.5;
            startPos.y = parentRect.size.y - cellSize_.y * 0.5;
            break;
        case Corner::UpperRight:
            startPos.x = parentRect.size.x - cellSize_.x * 0.5;
            startPos.y = parentRect.size.y - cellSize_.y * 0.5;
            break;
        case Corner::LowerLeft:
            startPos.x = cellSize_.x * 0.5;
            startPos.y = cellSize_.y * 0.5;
            break;
        case Corner::LowerRight:
            startPos.x = parentRect.size.x - cellSize_.x * 0.5;
            startPos.y = cellSize_.y * 0.5;
            break;
    }
    
    // Position children in grid
    int childIndex = 0;
    
    if (startAxis_ == Axis::Horizontal) {
        // Fill horizontally first
        for (int row = 0; row < rows && childIndex < static_cast<int>(children.size()); ++row) {
            for (int col = 0; col < cols && childIndex < static_cast<int>(children.size()); ++col) {
                auto* child = children[childIndex];
                
                // Calculate position
                Math::Vector2d position;
                if (startCorner_ == Corner::UpperLeft || startCorner_ == Corner::LowerLeft) {
                    position.x = startPos.x + col * (cellSize_.x + spacing_.x);
                } else {
                    position.x = startPos.x - col * (cellSize_.x + spacing_.x);
                }
                
                if (startCorner_ == Corner::UpperLeft || startCorner_ == Corner::UpperRight) {
                    position.y = startPos.y - row * (cellSize_.y + spacing_.y);
                } else {
                    position.y = startPos.y + row * (cellSize_.y + spacing_.y);
                }
                
                // Set child size and position
                child->SetSizeDelta(cellSize_);
                child->SetAnchoredPosition(position);
                
                childIndex++;
            }
        }
    } else {
        // Fill vertically first
        for (int col = 0; col < cols && childIndex < static_cast<int>(children.size()); ++col) {
            for (int row = 0; row < rows && childIndex < static_cast<int>(children.size()); ++row) {
                auto* child = children[childIndex];
                
                // Calculate position
                Math::Vector2d position;
                if (startCorner_ == Corner::UpperLeft || startCorner_ == Corner::LowerLeft) {
                    position.x = startPos.x + col * (cellSize_.x + spacing_.x);
                } else {
                    position.x = startPos.x - col * (cellSize_.x + spacing_.x);
                }
                
                if (startCorner_ == Corner::UpperLeft || startCorner_ == Corner::UpperRight) {
                    position.y = startPos.y - row * (cellSize_.y + spacing_.y);
                } else {
                    position.y = startPos.y + row * (cellSize_.y + spacing_.y);
                }
                
                // Set child size and position
                child->SetSizeDelta(cellSize_);
                child->SetAnchoredPosition(position);
                
                childIndex++;
            }
        }
    }
}

void GridLayoutGroup::CalculateGridDimensions(int childCount, int& rows, int& cols) const {
    if (constraintCount_ > 0) {
        // Fixed constraint
        if (startAxis_ == Axis::Horizontal) {
            cols = constraintCount_;
            rows = static_cast<int>(std::ceil(static_cast<double>(childCount) / constraintCount_));
        } else {
            rows = constraintCount_;
            cols = static_cast<int>(std::ceil(static_cast<double>(childCount) / constraintCount_));
        }
    } else {
        // Flexible - calculate based on available space
        RectTransform* rectTransform = GetRectTransform();
        if (!rectTransform) {
            rows = 1;
            cols = childCount;
            return;
        }
        
        RectTransform::Rect parentRect = rectTransform->GetRect();
        
        // Calculate how many cells fit
        double availableWidth = parentRect.size.x;
        double availableHeight = parentRect.size.y;
        
        cols = static_cast<int>(std::floor(availableWidth / (cellSize_.x + spacing_.x)));
        rows = static_cast<int>(std::floor(availableHeight / (cellSize_.y + spacing_.y)));
        
        if (cols < 1) cols = 1;
        if (rows < 1) rows = 1;
        
        // Ensure we have enough cells
        while (rows * cols < childCount) {
            if (startAxis_ == Axis::Horizontal) {
                rows++;
            } else {
                cols++;
            }
        }
    }
}

RectTransform* GridLayoutGroup::GetRectTransform() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    return gameObject->GetComponent<RectTransform>();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
