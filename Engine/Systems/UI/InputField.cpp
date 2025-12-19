#include "InputField.h"
#include "Text.h"
#include "Image.h"
#include "../../Core/GameObject/GameObject.h"
#include "EventSystem.h"
#include <algorithm>
#include <cctype>

namespace Engine {
namespace Systems {
namespace UI {

InputField::InputField() {
}

InputField::~InputField() {
}

ECS::ComponentTypeId InputField::GetTypeId() const {
    return ECS::GetComponentTypeId<InputField>();
}

void InputField::OnCreate() {
    CanvasRenderer::OnCreate();
    
    // Register event handler
    EventSystem::GetInstance().RegisterHandler(this);
    
    // Get text and image components
    textComponent_ = GetTextComponent();
    placeholderComponent_ = GetPlaceholderComponent();
    backgroundImage_ = GetBackgroundImage();
}

void InputField::OnDestroy() {
    // Unregister event handler
    EventSystem::GetInstance().UnregisterHandler(this);
    
    CanvasRenderer::OnDestroy();
}

void InputField::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
    
    // Update text display
    UpdateTextDisplay();
}

bool InputField::HandleEvent(const UIEventData& event) {
    if (!interactable_) {
        return false;
    }
    
    auto* gameObject = GetGameObject();
    if (!gameObject || event.selectedObject != gameObject) {
        if (isFocused_) {
            isFocused_ = false;
            UpdateTextDisplay();
        }
        return false;
    }
    
    switch (event.type) {
        case UIEventType::PointerEnter:
            isPointerOver_ = true;
            return true;
            
        case UIEventType::PointerExit:
            isPointerOver_ = false;
            return true;
            
        case UIEventType::PointerDown:
            if (event.button == 0) { // Left mouse button
                isFocused_ = true;
                UpdateTextDisplay();
                return true;
            }
            break;
            
        case UIEventType::KeyDown:
            if (isFocused_) {
                // Handle keyboard input
                // TODO: Process keyboard input from event
                return true;
            }
            break;
            
        default:
            break;
    }
    
    return false;
}

void InputField::SetText(const std::string& text) {
    std::string newText = text;
    
    // Apply character limit
    if (characterLimit_ > 0 && newText.length() > static_cast<size_t>(characterLimit_)) {
        newText = newText.substr(0, characterLimit_);
    }
    
    // Validate characters
    std::string validatedText;
    for (char c : newText) {
        if (ValidateCharacter(c)) {
            validatedText += c;
        }
    }
    
    if (validatedText != text_) {
        text_ = validatedText;
        cursorPosition_ = static_cast<int>(text_.length());
        UpdateTextDisplay();
        
        if (onValueChangedCallback_) {
            onValueChangedCallback_(text_);
        }
    }
}

void InputField::ProcessInput(char c) {
    if (!ValidateCharacter(c)) {
        return;
    }
    
    // Check character limit
    if (characterLimit_ > 0 && text_.length() >= static_cast<size_t>(characterLimit_)) {
        return;
    }
    
    // Insert character at cursor position
    text_.insert(cursorPosition_, 1, c);
    cursorPosition_++;
    
    UpdateTextDisplay();
    
    if (onValueChangedCallback_) {
        onValueChangedCallback_(text_);
    }
}

bool InputField::ValidateCharacter(char c) const {
    switch (characterValidation_) {
        case CharacterValidation::None:
            return true;
            
        case CharacterValidation::Integer:
            return std::isdigit(c) || c == '-';
            
        case CharacterValidation::Decimal:
            return std::isdigit(c) || c == '.' || c == '-';
            
        case CharacterValidation::Alphanumeric:
            return std::isalnum(c);
            
        case CharacterValidation::Name:
            return std::isalnum(c) || c == '_';
            
        case CharacterValidation::EmailAddress:
            return std::isalnum(c) || c == '@' || c == '.' || c == '_' || c == '-';
            
        default:
            return true;
    }
}

void InputField::UpdateTextDisplay() {
    // Update text component
    if (textComponent_) {
        if (inputType_ == InputType::Password && !text_.empty()) {
            std::string displayText(text_.length(), '*');
            textComponent_->SetText(displayText);
        } else {
            textComponent_->SetText(text_);
        }
        textComponent_->SetColor(isFocused_ ? Math::Color::black() : Math::Color(0.2f, 0.2f, 0.2f, 1.0f));
    }
    
    // Update placeholder component
    if (placeholderComponent_) {
        placeholderComponent_->SetText(placeholder_);
        placeholderComponent_->SetColor(Math::Color(0.5f, 0.5f, 0.5f, 1.0f));
        // Show placeholder only when text is empty and not focused
        placeholderComponent_->GetGameObject()->SetActive(text_.empty() && !isFocused_);
    }
    
    // Update background image
    if (backgroundImage_) {
        if (isFocused_) {
            backgroundImage_->SetColor(Math::Color(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (isPointerOver_) {
            backgroundImage_->SetColor(Math::Color(0.95f, 0.95f, 0.95f, 1.0f));
        } else {
            backgroundImage_->SetColor(Math::Color(0.9f, 0.9f, 0.9f, 1.0f));
        }
    }
}

Text* InputField::GetTextComponent() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    // Try to get Text component from this GameObject or children
    Text* text = gameObject->GetComponent<Text>();
    if (!text) {
        // Try children
        size_t childCount = gameObject->GetChildCount();
        for (size_t i = 0; i < childCount; ++i) {
            auto* child = gameObject->GetChild(i);
            if (child) {
                text = child->GetComponent<Text>();
                if (text) break;
            }
        }
    }
    
    return text;
}

Text* InputField::GetPlaceholderComponent() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    // Look for placeholder text in children
    size_t childCount = gameObject->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        auto* child = gameObject->GetChild(i);
        if (child && child->GetName() == "Placeholder") {
            return child->GetComponent<Text>();
        }
    }
    
    return nullptr;
}

Image* InputField::GetBackgroundImage() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    return gameObject->GetComponent<Image>();
}

void InputField::Render() {
    CanvasRenderer::Render();
}

} // namespace UI
} // namespace Systems
} // namespace Engine
