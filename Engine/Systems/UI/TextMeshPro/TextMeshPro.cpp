#include "TextMeshPro.h"
#include "../../../Core/GameObject/GameObject.h"
#include "../RectTransform.h"
#include "../../../Core/Log.h"
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Engine {
namespace Systems {
namespace UI {
namespace TextMeshPro {

TextMeshPro::TextMeshPro() {
}

TextMeshPro::~TextMeshPro() {
}

ECS::ComponentTypeId TextMeshPro::GetTypeId() const {
    return ECS::GetComponentTypeId<TextMeshPro>();
}

void TextMeshPro::OnCreate() {
    CanvasRenderer::OnCreate();
    
    // Create default material if none set
    if (!material_) {
        material_ = new Material();
    }
}

void TextMeshPro::OnDestroy() {
    if (material_) {
        delete material_;
        material_ = nullptr;
    }
    
    CanvasRenderer::OnDestroy();
}

void TextMeshPro::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
    
    if (textDirty_) {
        UpdateText();
        textDirty_ = false;
    }
}

void TextMeshPro::SetText(const std::string& text) {
    if (text_ != text) {
        text_ = text;
        textDirty_ = true;
    }
}

void TextMeshPro::SetFontAsset(FontAsset* fontAsset) {
    if (fontAsset_ != fontAsset) {
        fontAsset_ = fontAsset;
        textDirty_ = true;
    }
}

void TextMeshPro::SetMaterial(Material* material) {
    material_ = material;
}

void TextMeshPro::ForceUpdate() {
    textDirty_ = true;
}

void TextMeshPro::UpdateText() {
    if (!fontAsset_) {
        Core::Log::Warning("TextMeshPro: No font asset set");
        return;
    }
    
    // Parse rich text if enabled
    if (richTextEnabled_) {
        plainText_ = parser_.Parse(text_, richTextCharacters_);
    } else {
        plainText_ = text_;
        richTextCharacters_.clear();
        richTextCharacters_.resize(plainText_.length());
        for (size_t i = 0; i < plainText_.length(); ++i) {
            richTextCharacters_[i].characterId = static_cast<int>(plainText_[i]);
            richTextCharacters_[i].color = color_;
            richTextCharacters_[i].fontSize = fontSize_;
            richTextCharacters_[i].bold = false;
            richTextCharacters_[i].italic = false;
            richTextCharacters_[i].underline = false;
            richTextCharacters_[i].strikethrough = false;
            richTextCharacters_[i].alpha = 1.0;
            richTextCharacters_[i].offset = Math::Vector2d::zero;
            richTextCharacters_[i].rotation = 0.0;
            richTextCharacters_[i].scale = 1.0;
        }
    }
    
    // Layout text
    LayoutText();
    
    // Calculate bounds
    CalculateBounds();
}

void TextMeshPro::LayoutText() {
    if (!fontAsset_ || plainText_.empty()) {
        return;
    }
    
    // Get RectTransform for bounds
    RectTransform* rectTransform = GetGameObject()->GetComponent<RectTransform>();
    if (!rectTransform) {
        return;
    }
    
    RectTransform::Rect rect = rectTransform->GetRect();
    Math::Vector2d rectSize = rect.size;
    Math::Vector2d pivot = rectTransform->GetPivot();
    
    // Calculate starting position based on alignment
    Math::Vector2d startPos;
    startPos.x = -rectSize.x * pivot.x;
    startPos.y = -rectSize.y * pivot.y;
    
    // Current position
    double currentX = startPos.x;
    double currentY = startPos.y;
    
    // Calculate line height
    double lineHeight = fontSize_ + lineSpacing_;
    if (lineHeight <= 0.0) {
        lineHeight = fontSize_ * 1.2; // Default line spacing
    }
    
    // Track text bounds
    double minX = currentX;
    double maxX = currentX;
    double minY = currentY;
    double maxY = currentY;
    
    // Process each character
    for (size_t i = 0; i < plainText_.length() && i < richTextCharacters_.size(); ++i) {
        char c = plainText_[i];
        RichTextCharacter& charInfo = richTextCharacters_[i];
        
        // Handle newline
        if (c == '\n') {
            currentX = startPos.x;
            currentY -= lineHeight + paragraphSpacing_;
            continue;
        }
        
        // Get character info from font asset
        const CharacterInfo* charInfoData = fontAsset_->GetCharacterInfo(static_cast<int>(c));
        if (!charInfoData) {
            // Character not in font, skip or use fallback
            continue;
        }
        
        // Calculate character width (scaled by fontSize)
        double charWidth = (charInfoData->size.x * fontSize_) / fontAsset_->GetFontSize();
        double charHeight = (charInfoData->size.y * fontSize_) / fontAsset_->GetFontSize();
        
        // Apply character spacing
        double advance = (charInfoData->advance * fontSize_) / fontAsset_->GetFontSize() + characterSpacing_;
        
        // Check for word spacing (space character)
        if (c == ' ') {
            advance += wordSpacing_;
        }
        
        // Check text wrapping
        if (wrappingMode_ != TextWrappingMode::NoWrap) {
            if (currentX + charWidth > startPos.x + rectSize.x) {
                // Wrap to next line
                if (wrappingMode_ == TextWrappingMode::Normal) {
                    // Find last space to break at word boundary
                    size_t lastSpace = i;
                    while (lastSpace > 0 && plainText_[lastSpace] != ' ') {
                        lastSpace--;
                    }
                    
                    if (lastSpace > 0 && lastSpace < i) {
                        // Rewind to last space
                        i = lastSpace;
                        currentX = startPos.x;
                        currentY -= lineHeight;
                        continue;
                    }
                }
                
                // No word boundary found, wrap anyway
                currentX = startPos.x;
                currentY -= lineHeight;
            }
        }
        
        // Check overflow
        if (overflowMode_ == OverflowMode::Truncate) {
            if (currentY < startPos.y - rectSize.y) {
                break; // Out of bounds
            }
        } else if (overflowMode_ == OverflowMode::Ellipsis) {
            if (currentY < startPos.y - rectSize.y) {
                // Add ellipsis
                break;
            }
        }
        
        // Set character position
        charInfo.offset.x = currentX;
        charInfo.offset.y = currentY;
        
        // Update bounds
        minX = std::min(minX, currentX);
        maxX = std::max(maxX, currentX + charWidth);
        minY = std::min(minY, currentY);
        maxY = std::max(maxY, currentY + charHeight);
        
        // Advance position
        currentX += advance;
    }
    
    // Apply alignment offset
    double textWidth = maxX - minX;
    double textHeight = maxY - minY;
    
    // Horizontal alignment
    double alignOffsetX = 0.0;
    switch (alignment_) {
        case Alignment::TopLeft:
        case Alignment::MiddleLeft:
        case Alignment::BottomLeft:
            alignOffsetX = 0.0;
            break;
        case Alignment::TopCenter:
        case Alignment::MiddleCenter:
        case Alignment::BottomCenter:
            alignOffsetX = (rectSize.x - textWidth) * 0.5;
            break;
        case Alignment::TopRight:
        case Alignment::MiddleRight:
        case Alignment::BottomRight:
            alignOffsetX = rectSize.x - textWidth;
            break;
    }
    
    // Vertical alignment
    double alignOffsetY = 0.0;
    switch (alignment_) {
        case Alignment::TopLeft:
        case Alignment::TopCenter:
        case Alignment::TopRight:
            alignOffsetY = rectSize.y - textHeight;
            break;
        case Alignment::MiddleLeft:
        case Alignment::MiddleCenter:
        case Alignment::MiddleRight:
            alignOffsetY = (rectSize.y - textHeight) * 0.5;
            break;
        case Alignment::BottomLeft:
        case Alignment::BottomCenter:
        case Alignment::BottomRight:
            alignOffsetY = 0.0;
            break;
    }
    
    // Apply alignment offsets to all characters
    for (auto& charInfo : richTextCharacters_) {
        charInfo.offset.x += alignOffsetX;
        charInfo.offset.y += alignOffsetY;
    }
    
    // Update text bounds
    textBounds_.x = textWidth;
    textBounds_.y = textHeight;
}

void TextMeshPro::CalculateBounds() {
    if (!fontAsset_ || plainText_.empty()) {
        textBounds_ = Math::Vector2d::zero;
        return;
    }
    
    // Bounds are calculated in LayoutText()
    // This method is called after LayoutText() in UpdateText()
    // If bounds weren't calculated, estimate from text length
    if (textBounds_.x == 0.0 && textBounds_.y == 0.0) {
        // Estimate bounds
        double estimatedWidth = plainText_.length() * fontSize_ * 0.6;
        double estimatedHeight = fontSize_;
        textBounds_ = Math::Vector2d(estimatedWidth, estimatedHeight);
    }
}

void TextMeshPro::Render() {
    if (!GetGameObject() || !fontAsset_ || plainText_.empty()) {
        return;
    }
    
    // Get RectTransform
    RectTransform* rectTransform = GetGameObject()->GetComponent<RectTransform>();
    if (!rectTransform) {
        return;
    }
    
    // Set renderer color
    SetColor(color_);
    
    // Render text
    RenderText();
    
    CanvasRenderer::Render();
}

void TextMeshPro::RenderText() {
    // TODO: Implement text rendering
    // This should:
    // 1. Get character info from FontAsset
    // 2. Calculate character positions
    // 3. Render each character using SDF (Signed Distance Field)
    // 4. Apply text effects (shadow, outline, glow, etc.)
    // 5. Support rich text styling
    // 6. Handle character animations
}

} // namespace TextMeshPro
} // namespace UI
} // namespace Systems
} // namespace Engine
