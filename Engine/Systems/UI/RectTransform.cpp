#include "RectTransform.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Math/Quaterniond.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Systems {
namespace UI {

RectTransform::RectTransform() {
}

RectTransform::~RectTransform() {
}

ECS::ComponentTypeId RectTransform::GetTypeId() const {
    return ECS::GetComponentTypeId<RectTransform>();
}

void RectTransform::OnCreate() {
    UpdateTransform();
}

void RectTransform::OnDestroy() {
}

RectTransform::Rect RectTransform::GetRect() const {
    if (rectDirty_) {
        CalculateRect();
        rectDirty_ = false;
    }
    return cachedRect_;
}

void RectTransform::CalculateRect() const {
    // Get parent RectTransform
    RectTransform* parent = GetParentRectTransform();
    
    Math::Vector2d parentSize = Math::Vector2d(1920.0, 1080.0); // Default screen size
    if (parent) {
        Rect parentRect = parent->GetRect();
        parentSize = parentRect.size;
    }
    
    // Calculate anchor positions in parent space
    Math::Vector2d anchorMinPos = Math::Vector2d(
        anchorMin_.x * parentSize.x,
        anchorMin_.y * parentSize.y
    );
    Math::Vector2d anchorMaxPos = Math::Vector2d(
        anchorMax_.x * parentSize.x,
        anchorMax_.y * parentSize.y
    );
    
    // Calculate rect position and size
    Math::Vector2d anchorSize = anchorMaxPos - anchorMinPos;
    Math::Vector2d rectSize = anchorSize + sizeDelta_;
    
    // Calculate position (anchored position + anchor position)
    Math::Vector2d rectPosition = anchorMinPos + anchoredPosition_;
    
    // Adjust for pivot
    Math::Vector2d pivotOffset = Math::Vector2d(
        pivot_.x * rectSize.x,
        pivot_.y * rectSize.y
    );
    rectPosition = rectPosition - pivotOffset;
    
    cachedRect_.position = rectPosition;
    cachedRect_.size = rectSize;
}

Math::Vector2d RectTransform::GetWorldPosition() const {
    Rect localRect = GetRect();
    Math::Vector2d localPos = localRect.position;
    
    // Transform through parent hierarchy
    RectTransform* parent = GetParentRectTransform();
    if (parent) {
        Math::Matrix4d parentMatrix = parent->GetLocalToWorldMatrix();
        Math::Vector3d worldPos3D = parentMatrix.transformPoint(Math::Vector3d(localPos.x, localPos.y, 0.0));
        return Math::Vector2d(worldPos3D.x, worldPos3D.y);
    }
    
    return localPos;
}

Math::Matrix4d RectTransform::GetLocalToWorldMatrix() const {
    Rect rect = GetRect();
    Math::Vector2d pos = rect.position;
    
    // Build transform matrix: Translate -> Rotate -> Scale
    Math::Matrix4d matrix = Math::Matrix4d::identity;
    
    // Scale
    matrix = Math::Matrix4d::scale(Math::Vector3d(scale_.x, scale_.y, 1.0)) * matrix;
    
    // Rotate (around pivot)
    Math::Vector2d pivotPos = Math::Vector2d(
        rect.position.x + pivot_.x * rect.size.x,
        rect.position.y + pivot_.y * rect.size.y
    );
    Math::Matrix4d translateToPivot = Math::Matrix4d::translate(Math::Vector3d(-pivotPos.x, -pivotPos.y, 0.0));
    Math::Matrix4d rotate = Math::Matrix4d::rotateZ(rotationZ_ * 3.14159 / 180.0);
    Math::Matrix4d translateFromPivot = Math::Matrix4d::translate(Math::Vector3d(pivotPos.x, pivotPos.y, 0.0));
    matrix = translateFromPivot * rotate * translateToPivot * matrix;
    
    // Translate
    matrix = Math::Matrix4d::translate(Math::Vector3d(pos.x, pos.y, 0.0)) * matrix;
    
    // Transform through parent
    RectTransform* parent = GetParentRectTransform();
    if (parent) {
        matrix = parent->GetLocalToWorldMatrix() * matrix;
    }
    
    return matrix;
}

Math::Matrix4d RectTransform::GetWorldToLocalMatrix() const {
    return GetLocalToWorldMatrix().inverse();
}

void RectTransform::SetAnchorPreset(AnchorPreset preset) {
    switch (preset) {
        case AnchorPreset::TopLeft:
            anchorMin_ = Math::Vector2d(0.0, 1.0);
            anchorMax_ = Math::Vector2d(0.0, 1.0);
            pivot_ = Math::Vector2d(0.0, 1.0);
            break;
        case AnchorPreset::TopCenter:
            anchorMin_ = Math::Vector2d(0.5, 1.0);
            anchorMax_ = Math::Vector2d(0.5, 1.0);
            pivot_ = Math::Vector2d(0.5, 1.0);
            break;
        case AnchorPreset::TopRight:
            anchorMin_ = Math::Vector2d(1.0, 1.0);
            anchorMax_ = Math::Vector2d(1.0, 1.0);
            pivot_ = Math::Vector2d(1.0, 1.0);
            break;
        case AnchorPreset::MiddleLeft:
            anchorMin_ = Math::Vector2d(0.0, 0.5);
            anchorMax_ = Math::Vector2d(0.0, 0.5);
            pivot_ = Math::Vector2d(0.0, 0.5);
            break;
        case AnchorPreset::MiddleCenter:
            anchorMin_ = Math::Vector2d(0.5, 0.5);
            anchorMax_ = Math::Vector2d(0.5, 0.5);
            pivot_ = Math::Vector2d(0.5, 0.5);
            break;
        case AnchorPreset::MiddleRight:
            anchorMin_ = Math::Vector2d(1.0, 0.5);
            anchorMax_ = Math::Vector2d(1.0, 0.5);
            pivot_ = Math::Vector2d(1.0, 0.5);
            break;
        case AnchorPreset::BottomLeft:
            anchorMin_ = Math::Vector2d(0.0, 0.0);
            anchorMax_ = Math::Vector2d(0.0, 0.0);
            pivot_ = Math::Vector2d(0.0, 0.0);
            break;
        case AnchorPreset::BottomCenter:
            anchorMin_ = Math::Vector2d(0.5, 0.0);
            anchorMax_ = Math::Vector2d(0.5, 0.0);
            pivot_ = Math::Vector2d(0.5, 0.0);
            break;
        case AnchorPreset::BottomRight:
            anchorMin_ = Math::Vector2d(1.0, 0.0);
            anchorMax_ = Math::Vector2d(1.0, 0.0);
            pivot_ = Math::Vector2d(1.0, 0.0);
            break;
        case AnchorPreset::StretchAll:
            anchorMin_ = Math::Vector2d(0.0, 0.0);
            anchorMax_ = Math::Vector2d(1.0, 1.0);
            pivot_ = Math::Vector2d(0.5, 0.5);
            break;
        // Add more presets as needed
        default:
            break;
    }
    rectDirty_ = true;
}

RectTransform* RectTransform::GetParentRectTransform() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    auto* parent = gameObject->GetParent();
    if (!parent) {
        return nullptr;
    }
    
    return parent->GetComponent<RectTransform>();
}

std::vector<RectTransform*> RectTransform::GetChildRectTransforms() const {
    std::vector<RectTransform*> children;
    
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return children;
    }
    
    size_t childCount = gameObject->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        auto* child = gameObject->GetChild(i);
        if (child) {
            auto* rectTransform = child->GetComponent<RectTransform>();
            if (rectTransform) {
                children.push_back(rectTransform);
            }
        }
    }
    
    return children;
}

void RectTransform::UpdateTransform() {
    rectDirty_ = true;
}

} // namespace UI
} // namespace Systems
} // namespace Engine
