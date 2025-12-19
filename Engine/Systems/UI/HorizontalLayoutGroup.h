#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector2d.h"

namespace Engine {
namespace Systems {
namespace UI {

// Forward declarations
class RectTransform;

/**
 * @brief HorizontalLayoutGroup - 水平布局组件
 * 
 * 类似于Unity的HorizontalLayoutGroup，用于水平排列子元素
 */
class HorizontalLayoutGroup : public Core::Component {
public:
    HorizontalLayoutGroup();
    ~HorizontalLayoutGroup() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    
    // Layout properties
    double GetSpacing() const { return spacing_; }
    void SetSpacing(double spacing) { spacing_ = spacing; }
    
    bool GetChildControlWidth() const { return childControlWidth_; }
    void SetChildControlWidth(bool control) { childControlWidth_ = control; }
    
    bool GetChildControlHeight() const { return childControlHeight_; }
    void SetChildControlHeight(bool control) { childControlHeight_ = control; }
    
    bool GetChildForceExpandWidth() const { return childForceExpandWidth_; }
    void SetChildForceExpandWidth(bool expand) { childForceExpandWidth_ = expand; }
    
    bool GetChildForceExpandHeight() const { return childForceExpandHeight_; }
    void SetChildForceExpandHeight(bool expand) { childForceExpandHeight_ = expand; }
    
    /**
     * @brief 计算并应用布局
     */
    void CalculateLayout();
    
    /**
     * @brief 设置布局需要重新计算
     */
    void SetDirty() { isDirty_ = true; }

private:
    double spacing_ = 0.0;
    bool childControlWidth_ = false;
    bool childControlHeight_ = false;
    bool childForceExpandWidth_ = false;
    bool childForceExpandHeight_ = false;
    bool isDirty_ = true;
    
    // Calculate layout for children
    void CalculateLayoutForChildren();
    
    // Get RectTransform
    RectTransform* GetRectTransform() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
