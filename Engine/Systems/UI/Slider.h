#pragma once

#include "CanvasRenderer.h"
#include "EventSystem.h"
#include "../../Core/Math/Color.h"
#include "../../Core/Math/Vector2d.h"
#include <functional>

namespace Engine {
namespace Systems {
namespace UI {

// Forward declarations
class Image;

/**
 * @brief Slider - 滑动条组件
 * 
 * 类似于Unity的Slider组件，用于数值滑动输入
 */
class Slider : public CanvasRenderer, public IUIEventHandler {
public:
    /**
     * @brief 滑动方向
     */
    enum class Direction {
        LeftToRight,
        RightToLeft,
        BottomToTop,
        TopToBottom
    };
    
    Slider();
    ~Slider() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // IUIEventHandler interface
    bool HandleEvent(const UIEventData& event) override;
    
    // Slider properties
    double GetValue() const { return value_; }
    void SetValue(double value);
    
    double GetMinValue() const { return minValue_; }
    void SetMinValue(double min) { minValue_ = min; }
    
    double GetMaxValue() const { return maxValue_; }
    void SetMaxValue(double max) { maxValue_ = max; }
    
    bool IsWholeNumbers() const { return wholeNumbers_; }
    void SetWholeNumbers(bool whole) { wholeNumbers_ = whole; }
    
    Direction GetDirection() const { return direction_; }
    void SetDirection(Direction dir) { direction_ = dir; }
    
    bool IsInteractable() const { return interactable_; }
    void SetInteractable(bool interactable) { interactable_ = interactable; }
    
    // Events
    using OnValueChangedCallback = std::function<void(double)>;
    
    void SetOnValueChanged(OnValueChangedCallback callback) { onValueChangedCallback_ = callback; }
    
    // Render slider
    void Render() override;

private:
    double value_ = 0.0;
    double minValue_ = 0.0;
    double maxValue_ = 1.0;
    bool wholeNumbers_ = false;
    Direction direction_ = Direction::LeftToRight;
    bool interactable_ = true;
    
    bool isDragging_ = false;
    bool isPointerOver_ = false;
    
    // UI components
    Image* backgroundImage_ = nullptr;
    Image* fillImage_ = nullptr;
    Image* handleImage_ = nullptr;
    
    OnValueChangedCallback onValueChangedCallback_;
    
    // Calculate normalized value (0.0 to 1.0)
    double GetNormalizedValue() const;
    
    // Set value from normalized position
    void SetNormalizedValue(double normalized);
    
    // Convert screen position to normalized value
    double ScreenToNormalized(const Math::Vector2d& screenPos) const;
    
    // Update visual representation
    void UpdateVisuals();
    
    // Get UI components
    Image* GetBackgroundImage() const;
    Image* GetFillImage() const;
    Image* GetHandleImage() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
