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

/**
 * @brief Toggle - 开关组件
 * 
 * 类似于Unity的Toggle组件，用于布尔值切换
 */
class Toggle : public CanvasRenderer, public IUIEventHandler {
public:
    Toggle();
    ~Toggle() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // IUIEventHandler interface
    bool HandleEvent(const UIEventData& event) override;
    
    // Toggle properties
    bool IsOn() const { return isOn_; }
    void SetIsOn(bool on);
    
    bool IsInteractable() const { return interactable_; }
    void SetInteractable(bool interactable) { interactable_ = interactable; }
    
    // Events
    using OnValueChangedCallback = std::function<void(bool)>;
    
    void SetOnValueChanged(OnValueChangedCallback callback) { onValueChangedCallback_ = callback; }
    
    // Render toggle
    void Render() override;

private:
    bool isOn_ = false;
    bool interactable_ = true;
    bool isPointerOver_ = false;
    
    // UI components
    Image* backgroundImage_ = nullptr;
    Image* checkmarkImage_ = nullptr;
    
    OnValueChangedCallback onValueChangedCallback_;
    
    // Update visual representation
    void UpdateVisuals();
    
    // Get UI components
    Image* GetBackgroundImage() const;
    Image* GetCheckmarkImage() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
