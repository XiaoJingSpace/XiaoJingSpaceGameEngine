#include "Text.h"
#include "../../Core/GameObject/GameObject.h"
#include "RectTransform.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace UI {

Text::Text() {
}

Text::~Text() {
}

ECS::ComponentTypeId Text::GetTypeId() const {
    return ECS::GetComponentTypeId<Text>();
}

void Text::OnCreate() {
    CanvasRenderer::OnCreate();
}

void Text::OnDestroy() {
    CanvasRenderer::OnDestroy();
}

void Text::Update(double deltaTime) {
    CanvasRenderer::Update(deltaTime);
}

void Text::Render() {
    if (!GetGameObject()) {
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

void Text::RenderText() {
    // Clear previous triangles
    Clear();
    
    if (text_.empty()) {
        return;
    }
    
    // Get rect from RectTransform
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
    
    // Adjust for text alignment
    double textWidth = CalculateTextWidth();
    double textHeight = static_cast<double>(fontSize_);
    
    // Horizontal alignment
    switch (alignment_) {
        case Alignment::UpperLeft:
        case Alignment::MiddleLeft:
        case Alignment::LowerLeft:
            // Left aligned (default)
            break;
        case Alignment::UpperCenter:
        case Alignment::MiddleCenter:
        case Alignment::LowerCenter:
            startPos.x += (rectSize.x - textWidth) * 0.5;
            break;
        case Alignment::UpperRight:
        case Alignment::MiddleRight:
        case Alignment::LowerRight:
            startPos.x += rectSize.x - textWidth;
            break;
    }
    
    // Vertical alignment
    switch (alignment_) {
        case Alignment::UpperLeft:
        case Alignment::UpperCenter:
        case Alignment::UpperRight:
            startPos.y += rectSize.y - textHeight;
            break;
        case Alignment::MiddleLeft:
        case Alignment::MiddleCenter:
        case Alignment::MiddleRight:
            startPos.y += (rectSize.y - textHeight) * 0.5;
            break;
        case Alignment::LowerLeft:
        case Alignment::LowerCenter:
        case Alignment::LowerRight:
            // Bottom aligned (default)
            break;
    }
    
    // Render each character
    double currentX = startPos.x;
    double currentY = startPos.y;
    const double lineSpacing = 1.2;  // Line spacing multiplier
    
    for (size_t i = 0; i < text_.length(); ++i) {
        char c = text_[i];
        
        // Handle newline
        if (c == '\n') {
            currentX = startPos.x;
            currentY -= fontSize_ * lineSpacing;
            continue;
        }
        
        // Get character info from font
        // For now, use a simple character width
        double charWidth = fontSize_ * 0.6;  // Approximate
        
        // Check if character fits in rect
        if (currentX + charWidth > startPos.x + rectSize.x) {
            if (overflow_ == Overflow::HorizontalOverflow) {
                // Wrap to next line
                currentX = startPos.x;
                currentY -= fontSize_ * lineSpacing;
            } else if (overflow_ == Overflow::Truncate) {
                break;  // Truncate
            }
            // Overflow mode: continue rendering outside rect
        }
        
        // Render character as a simple quad
        // In a full implementation, this would use font glyph data
        Math::Vector2d charMin(currentX, currentY);
        Math::Vector2d charMax(currentX + charWidth, currentY + fontSize_);
        
        // Triangle 1
        AddTriangle(
            Math::Vector2d(charMin.x, charMin.y),
            Math::Vector2d(charMin.x, charMax.y),
            Math::Vector2d(charMax.x, charMax.y)
        );
        
        // Triangle 2
        AddTriangle(
            Math::Vector2d(charMin.x, charMin.y),
            Math::Vector2d(charMax.x, charMax.y),
            Math::Vector2d(charMax.x, charMin.y)
        );
        
        currentX += charWidth;
    }
}

double Text::CalculateTextWidth() const {
    // Simple calculation: character count * average width
    double charWidth = fontSize_ * 0.6;
    size_t lineCount = 1;
    for (char c : text_) {
        if (c == '\n') {
            lineCount++;
        }
    }
    
    // Find longest line
    size_t maxLineLength = 0;
    size_t currentLineLength = 0;
    for (char c : text_) {
        if (c == '\n') {
            maxLineLength = std::max(maxLineLength, currentLineLength);
            currentLineLength = 0;
        } else {
            currentLineLength++;
        }
    }
    maxLineLength = std::max(maxLineLength, currentLineLength);
    
    return maxLineLength * charWidth;
}

} // namespace UI
} // namespace Systems
} // namespace Engine
