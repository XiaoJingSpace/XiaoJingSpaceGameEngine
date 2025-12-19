#pragma once

#include "CanvasRenderer.h"
#include "EventSystem.h"
#include "../../Core/Math/Vector2d.h"
#include "../../Core/Math/Color.h"

namespace Engine {
namespace Systems {
namespace UI {

// Forward declarations
class RectTransform;
class Image;

/**
 * @brief ScrollView - 滚动视图组件
 * 
 * 类似于Unity的ScrollView组件，用于可滚动内容区域
 */
class ScrollView : public CanvasRenderer, public IUIEventHandler {
public:
    /**
     * @brief 滚动方向
     */
    enum class ScrollDirection {
        Vertical,
        Horizontal,
        Both
    };
    
    ScrollView();
    ~ScrollView() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // IUIEventHandler interface
    bool HandleEvent(const UIEventData& event) override;
    
    // ScrollView properties
    ScrollDirection GetScrollDirection() const { return scrollDirection_; }
    void SetScrollDirection(ScrollDirection direction) { scrollDirection_ = direction; }
    
    Math::Vector2d GetContentSize() const { return contentSize_; }
    void SetContentSize(const Math::Vector2d& size) { contentSize_ = size; }
    
    Math::Vector2d GetScrollPosition() const { return scrollPosition_; }
    void SetScrollPosition(const Math::Vector2d& position);
    
    bool IsHorizontalScrollbarVisible() const { return horizontalScrollbarVisible_; }
    void SetHorizontalScrollbarVisible(bool visible) { horizontalScrollbarVisible_ = visible; }
    
    bool IsVerticalScrollbarVisible() const { return verticalScrollbarVisible_; }
    void SetVerticalScrollbarVisible(bool visible) { verticalScrollbarVisible_ = visible; }
    
    bool IsInteractable() const { return interactable_; }
    void SetInteractable(bool interactable) { interactable_ = interactable; }
    
    // Render scroll view
    void Render() override;

private:
    ScrollDirection scrollDirection_ = ScrollDirection::Vertical;
    Math::Vector2d contentSize_ = Math::Vector2d::zero;
    Math::Vector2d scrollPosition_ = Math::Vector2d::zero;
    bool horizontalScrollbarVisible_ = true;
    bool verticalScrollbarVisible_ = true;
    bool interactable_ = true;
    
    bool isDragging_ = false;
    bool isPointerOver_ = false;
    Math::Vector2d dragStartPosition_ = Math::Vector2d::zero;
    Math::Vector2d dragStartScrollPosition_ = Math::Vector2d::zero;
    
    // UI components
    RectTransform* viewportRectTransform_ = nullptr;
    RectTransform* contentRectTransform_ = nullptr;
    Image* backgroundImage_ = nullptr;
    
    // Update scroll position
    void UpdateScrollPosition();
    
    // Clamp scroll position
    void ClampScrollPosition();
    
    // Get UI components
    RectTransform* GetViewportRectTransform() const;
    RectTransform* GetContentRectTransform() const;
    Image* GetBackgroundImage() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
