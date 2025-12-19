#pragma once

#include "CanvasRenderer.h"
#include "EventSystem.h"
#include "../../Core/Math/Color.h"
#include <functional>

namespace Engine {
namespace Systems {
namespace UI {

// Forward declarations
class Image;
class Text;

/**
 * @brief Button - 按钮组件
 * 
 * 类似于Unity的Button组件，处理按钮点击事件
 */
class Button : public CanvasRenderer, public IUIEventHandler {
public:
    Button();
    ~Button() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // IUIEventHandler interface
    bool HandleEvent(const UIEventData& event) override;
    
    // Button properties
    bool IsInteractable() const { return interactable_; }
    void SetInteractable(bool interactable) { interactable_ = interactable; }
    
    Math::Color GetNormalColor() const { return normalColor_; }
    void SetNormalColor(const Math::Color& color) { normalColor_ = color; }
    
    Math::Color GetHighlightedColor() const { return highlightedColor_; }
    void SetHighlightedColor(const Math::Color& color) { highlightedColor_ = color; }
    
    Math::Color GetPressedColor() const { return pressedColor_; }
    void SetPressedColor(const Math::Color& color) { pressedColor_ = color; }
    
    Math::Color GetDisabledColor() const { return disabledColor_; }
    void SetDisabledColor(const Math::Color& color) { disabledColor_ = color; }
    
    // Button state
    enum class ButtonState {
        Normal,
        Highlighted,
        Pressed,
        Disabled
    };
    
    ButtonState GetState() const { return state_; }
    
    // Events
    using OnClickCallback = std::function<void()>;
    void SetOnClick(OnClickCallback callback) { onClickCallback_ = callback; }
    
    // Render button
    void Render() override;

private:
    bool interactable_ = true;
    Math::Color normalColor_ = Math::Color(0.2f, 0.6f, 1.0f, 1.0f);      // Blue
    Math::Color highlightedColor_ = Math::Color(0.3f, 0.7f, 1.0f, 1.0f); // Light blue
    Math::Color pressedColor_ = Math::Color(0.1f, 0.5f, 0.9f, 1.0f);    // Dark blue
    Math::Color disabledColor_ = Math::Color(0.5f, 0.5f, 0.5f, 1.0f);    // Gray
    
    ButtonState state_ = ButtonState::Normal;
    bool isPointerOver_ = false;
    bool isPressed_ = false;
    
    OnClickCallback onClickCallback_;
    
    // Update button state
    void UpdateState();
    
    // Get target image component
    Image* GetTargetImage() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
