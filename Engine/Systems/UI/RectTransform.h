#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector2d.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Matrix4d.h"

namespace Engine {
namespace Systems {
namespace UI {

/**
 * @brief RectTransform - UI专用的Transform组件
 * 
 * 类似于Unity的RectTransform，使用Rect（矩形）而不是3D Transform
 * 支持锚点、轴心、尺寸等UI布局概念
 */
class RectTransform : public Core::Component {
public:
    /**
     * @brief 锚点预设
     */
    enum class AnchorPreset {
        TopLeft, TopCenter, TopRight,
        MiddleLeft, MiddleCenter, MiddleRight,
        BottomLeft, BottomCenter, BottomRight,
        StretchTop, StretchMiddle, StretchBottom,
        StretchLeft, StretchCenter, StretchRight,
        StretchAll
    };
    
    RectTransform();
    ~RectTransform() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    
    // Position (anchored position)
    Math::Vector2d GetAnchoredPosition() const { return anchoredPosition_; }
    void SetAnchoredPosition(const Math::Vector2d& pos) { anchoredPosition_ = pos; }
    
    // Size Delta (size relative to anchors)
    Math::Vector2d GetSizeDelta() const { return sizeDelta_; }
    void SetSizeDelta(const Math::Vector2d& size) { sizeDelta_ = size; }
    
    // Anchors (min and max anchor points, normalized 0-1)
    Math::Vector2d GetAnchorMin() const { return anchorMin_; }
    Math::Vector2d GetAnchorMax() const { return anchorMax_; }
    void SetAnchors(const Math::Vector2d& min, const Math::Vector2d& max) {
        anchorMin_ = min;
        anchorMax_ = max;
    }
    
    // Pivot (normalized 0-1, where (0,0) is bottom-left, (1,1) is top-right)
    Math::Vector2d GetPivot() const { return pivot_; }
    void SetPivot(const Math::Vector2d& pivot) { pivot_ = pivot; }
    
    // Rotation (Z-axis rotation in degrees)
    double GetRotationZ() const { return rotationZ_; }
    void SetRotationZ(double rotation) { rotationZ_ = rotation; }
    
    // Scale
    Math::Vector2d GetScale() const { return scale_; }
    void SetScale(const Math::Vector2d& scale) { scale_ = scale; }
    void SetScale(double x, double y) { scale_.x = x; scale_.y = y; }
    
    // Rect (calculated rectangle in local space)
    struct Rect {
        Math::Vector2d position;  // Bottom-left corner
        Math::Vector2d size;       // Width and height
    };
    
    Rect GetRect() const;
    
    // World position (calculated from anchors and position)
    Math::Vector2d GetWorldPosition() const;
    
    // Get local to world matrix
    Math::Matrix4d GetLocalToWorldMatrix() const;
    
    // Get world to local matrix
    Math::Matrix4d GetWorldToLocalMatrix() const;
    
    // Set anchor preset
    void SetAnchorPreset(AnchorPreset preset);
    
    // Get parent RectTransform
    RectTransform* GetParentRectTransform() const;
    
    // Get child RectTransforms
    std::vector<RectTransform*> GetChildRectTransforms() const;
    
    // Update transform (recalculate world position, etc.)
    void UpdateTransform();

private:
    // Anchored position (offset from anchor)
    Math::Vector2d anchoredPosition_ = Math::Vector2d::zero;
    
    // Size delta (size relative to anchors)
    Math::Vector2d sizeDelta_ = Math::Vector2d::zero;
    
    // Anchors (normalized 0-1)
    Math::Vector2d anchorMin_ = Math::Vector2d(0.5, 0.5);  // Center by default
    Math::Vector2d anchorMax_ = Math::Vector2d(0.5, 0.5);
    
    // Pivot (normalized 0-1)
    Math::Vector2d pivot_ = Math::Vector2d(0.5, 0.5);  // Center by default
    
    // Rotation (Z-axis only for UI)
    double rotationZ_ = 0.0;
    
    // Scale
    Math::Vector2d scale_ = Math::Vector2d::one;
    
    // Cached rect
    mutable Rect cachedRect_;
    mutable bool rectDirty_ = true;
    
    // Calculate rect from anchors, pivot, and size
    void CalculateRect() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
