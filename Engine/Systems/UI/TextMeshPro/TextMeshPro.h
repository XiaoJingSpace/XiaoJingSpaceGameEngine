#pragma once

#include "../CanvasRenderer.h"
#include "FontAsset.h"
#include "Material.h"
#include "RichTextParser.h"
#include "../../../Core/Math/Color.h"
#include "../../../Core/Math/Vector2d.h"
#include <string>
#include <vector>
#include <memory>

namespace Engine {
namespace Systems {
namespace UI {
namespace TextMeshPro {

/**
 * @brief TextMeshPro - 高级文本渲染组件
 * 
 * 类似于Unity的TextMeshPro组件，提供高质量文本渲染
 */
class TextMeshPro : public CanvasRenderer {
public:
    /**
     * @brief 文本对齐方式
     */
    enum class Alignment {
        TopLeft, TopCenter, TopRight,
        MiddleLeft, MiddleCenter, MiddleRight,
        BottomLeft, BottomCenter, BottomRight
    };
    
    /**
     * @brief 文本溢出处理
     */
    enum class OverflowMode {
        Overflow,          // 溢出
        Ellipsis,          // 省略号
        Masking,           // 遮罩
        Truncate,          // 截断
        Page               // 分页
    };
    
    /**
     * @brief 文本包装模式
     */
    enum class TextWrappingMode {
        NoWrap,            // 不换行
        Normal,            // 正常换行
        NoBreaking         // 不打断单词
    };
    
    TextMeshPro();
    ~TextMeshPro() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // Text properties
    const std::string& GetText() const { return text_; }
    void SetText(const std::string& text);
    
    FontAsset* GetFontAsset() const { return fontAsset_; }
    void SetFontAsset(FontAsset* fontAsset);
    
    Material* GetMaterial() const { return material_; }
    void SetMaterial(Material* material);
    
    Math::Color GetColor() const { return color_; }
    void SetColor(const Math::Color& color) { color_ = color; }
    
    int GetFontSize() const { return fontSize_; }
    void SetFontSize(int size) { fontSize_ = size; }
    
    Alignment GetAlignment() const { return alignment_; }
    void SetAlignment(Alignment align) { alignment_ = align; }
    
    OverflowMode GetOverflowMode() const { return overflowMode_; }
    void SetOverflowMode(OverflowMode mode) { overflowMode_ = mode; }
    
    TextWrappingMode GetTextWrappingMode() const { return wrappingMode_; }
    void SetTextWrappingMode(TextWrappingMode mode) { wrappingMode_ = mode; }
    
    double GetLineSpacing() const { return lineSpacing_; }
    void SetLineSpacing(double spacing) { lineSpacing_ = spacing; }
    
    double GetCharacterSpacing() const { return characterSpacing_; }
    void SetCharacterSpacing(double spacing) { characterSpacing_ = spacing; }
    
    double GetWordSpacing() const { return wordSpacing_; }
    void SetWordSpacing(double spacing) { wordSpacing_ = spacing; }
    
    double GetParagraphSpacing() const { return paragraphSpacing_; }
    void SetParagraphSpacing(double spacing) { paragraphSpacing_ = spacing; }
    
    bool GetRichTextEnabled() const { return richTextEnabled_; }
    void SetRichTextEnabled(bool enabled) { richTextEnabled_ = enabled; }
    
    bool GetAutoSizeEnabled() const { return autoSizeEnabled_; }
    void SetAutoSizeEnabled(bool enabled) { autoSizeEnabled_ = enabled; }
    
    int GetMinFontSize() const { return minFontSize_; }
    void SetMinFontSize(int size) { minFontSize_ = size; }
    
    int GetMaxFontSize() const { return maxFontSize_; }
    void SetMaxFontSize(int size) { maxFontSize_ = size; }
    
    // Text bounds
    Math::Vector2d GetTextBounds() const { return textBounds_; }
    
    // Render text
    void Render() override;
    
    // Force text update
    void ForceUpdate();

private:
    std::string text_;
    FontAsset* fontAsset_ = nullptr;
    Material* material_ = nullptr;
    Math::Color color_ = Math::Color::white();
    int fontSize_ = 16;
    Alignment alignment_ = Alignment::MiddleLeft;
    OverflowMode overflowMode_ = OverflowMode::Overflow;
    TextWrappingMode wrappingMode_ = TextWrappingMode::Normal;
    
    double lineSpacing_ = 0.0;
    double characterSpacing_ = 0.0;
    double wordSpacing_ = 0.0;
    double paragraphSpacing_ = 0.0;
    
    bool richTextEnabled_ = true;
    bool autoSizeEnabled_ = false;
    int minFontSize_ = 10;
    int maxFontSize_ = 40;
    
    // Parsed text data
    std::string plainText_;
    std::vector<RichTextCharacter> richTextCharacters_;
    
    // Text bounds
    Math::Vector2d textBounds_ = Math::Vector2d::zero;
    
    // Dirty flag
    bool textDirty_ = true;
    
    // Parser
    RichTextParser parser_;
    
    // Update text (parse, layout, etc.)
    void UpdateText();
    
    // Layout text
    void LayoutText();
    
    // Render implementation
    void RenderText();
    
    // Calculate text bounds
    void CalculateBounds();
};

} // namespace TextMeshPro
} // namespace UI
} // namespace Systems
} // namespace Engine
