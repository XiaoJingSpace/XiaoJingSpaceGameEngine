#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector2d.h"

namespace Engine {
namespace Systems {
namespace UI {

// Forward declarations
class RectTransform;

/**
 * @brief GridLayoutGroup - 网格布局组件
 * 
 * 类似于Unity的GridLayoutGroup，用于网格排列子元素
 */
class GridLayoutGroup : public Core::Component {
public:
    /**
     * @brief 起始角
     */
    enum class Corner {
        UpperLeft,
        UpperRight,
        LowerLeft,
        LowerRight
    };
    
    /**
     * @brief 轴方向
     */
    enum class Axis {
        Horizontal,
        Vertical
    };
    
    GridLayoutGroup();
    ~GridLayoutGroup() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    
    // Layout properties
    Math::Vector2d GetCellSize() const { return cellSize_; }
    void SetCellSize(const Math::Vector2d& size) { cellSize_ = size; SetDirty(); }
    
    Math::Vector2d GetSpacing() const { return spacing_; }
    void SetSpacing(const Math::Vector2d& spacing) { spacing_ = spacing; SetDirty(); }
    
    Corner GetStartCorner() const { return startCorner_; }
    void SetStartCorner(Corner corner) { startCorner_ = corner; SetDirty(); }
    
    Axis GetStartAxis() const { return startAxis_; }
    void SetStartAxis(Axis axis) { startAxis_ = axis; SetDirty(); }
    
    int GetConstraintCount() const { return constraintCount_; }
    void SetConstraintCount(int count) { constraintCount_ = count; SetDirty(); }
    
    /**
     * @brief 计算并应用布局
     */
    void CalculateLayout();
    
    /**
     * @brief 设置布局需要重新计算
     */
    void SetDirty() { isDirty_ = true; }

private:
    Math::Vector2d cellSize_ = Math::Vector2d(100.0, 100.0);
    Math::Vector2d spacing_ = Math::Vector2d::zero;
    Corner startCorner_ = Corner::UpperLeft;
    Axis startAxis_ = Axis::Horizontal;
    int constraintCount_ = 0; // 0 = flexible, >0 = fixed row/column count
    bool isDirty_ = true;
    
    // Calculate layout for children
    void CalculateLayoutForChildren();
    
    // Calculate grid dimensions
    void CalculateGridDimensions(int childCount, int& rows, int& cols) const;
    
    // Get RectTransform
    RectTransform* GetRectTransform() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
