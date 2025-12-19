#pragma once

#include "CanvasRenderer.h"
#include "EventSystem.h"
#include "../../Core/Math/Color.h"
#include <string>
#include <functional>

namespace Engine {
namespace Systems {
namespace UI {

// Forward declarations
class Text;
class Image;

/**
 * @brief InputField - 输入框组件
 * 
 * 类似于Unity的InputField组件，用于文本输入
 */
class InputField : public CanvasRenderer, public IUIEventHandler {
public:
    /**
     * @brief 输入类型
     */
    enum class InputType {
        Standard,       // 标准输入
        Password,       // 密码输入（显示*）
        IntegerNumber,  // 整数
        DecimalNumber   // 小数
    };
    
    /**
     * @brief 字符限制
     */
    enum class CharacterValidation {
        None,           // 无限制
        Integer,        // 整数
        Decimal,        // 小数
        Alphanumeric,   // 字母数字
        Name,           // 名称（字母、数字、下划线）
        EmailAddress    // 邮箱地址
    };
    
    InputField();
    ~InputField() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // IUIEventHandler interface
    bool HandleEvent(const UIEventData& event) override;
    
    // InputField properties
    const std::string& GetText() const { return text_; }
    void SetText(const std::string& text);
    
    const std::string& GetPlaceholder() const { return placeholder_; }
    void SetPlaceholder(const std::string& placeholder) { placeholder_ = placeholder; }
    
    InputType GetInputType() const { return inputType_; }
    void SetInputType(InputType type) { inputType_ = type; }
    
    CharacterValidation GetCharacterValidation() const { return characterValidation_; }
    void SetCharacterValidation(CharacterValidation validation) { characterValidation_ = validation; }
    
    int GetCharacterLimit() const { return characterLimit_; }
    void SetCharacterLimit(int limit) { characterLimit_ = limit; }
    
    bool IsInteractable() const { return interactable_; }
    void SetInteractable(bool interactable) { interactable_ = interactable; }
    
    bool IsFocused() const { return isFocused_; }
    
    // Events
    using OnValueChangedCallback = std::function<void(const std::string&)>;
    using OnEndEditCallback = std::function<void(const std::string&)>;
    
    void SetOnValueChanged(OnValueChangedCallback callback) { onValueChangedCallback_ = callback; }
    void SetOnEndEdit(OnEndEditCallback callback) { onEndEditCallback_ = callback; }
    
    // Render input field
    void Render() override;

private:
    std::string text_;
    std::string placeholder_;
    InputType inputType_ = InputType::Standard;
    CharacterValidation characterValidation_ = CharacterValidation::None;
    int characterLimit_ = 0; // 0 = unlimited
    bool interactable_ = true;
    bool isFocused_ = false;
    bool isPointerOver_ = false;
    
    // Cursor position
    int cursorPosition_ = 0;
    int selectionStart_ = 0;
    int selectionEnd_ = 0;
    
    // Text components
    Text* textComponent_ = nullptr;
    Text* placeholderComponent_ = nullptr;
    Image* backgroundImage_ = nullptr;
    
    OnValueChangedCallback onValueChangedCallback_;
    OnEndEditCallback onEndEditCallback_;
    
    // Process input
    void ProcessInput(char c);
    bool ValidateCharacter(char c) const;
    void UpdateTextDisplay();
    
    // Get text component
    Text* GetTextComponent() const;
    Text* GetPlaceholderComponent() const;
    Image* GetBackgroundImage() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
