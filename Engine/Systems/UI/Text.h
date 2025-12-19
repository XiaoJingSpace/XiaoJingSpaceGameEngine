#pragma once

#include "CanvasRenderer.h"
#include "../../Core/Math/Color.h"
#include <string>

namespace Engine {
namespace Systems {
namespace UI {

/**
 * @brief Text - 文本组件
 * 
 * 类似于Unity的Text组件，用于显示文本
 */
class Text : public CanvasRenderer {
public:
    /**
     * @brief 文本对齐方式
     */
    enum class Alignment {
        UpperLeft, UpperCenter, UpperRight,
        MiddleLeft, MiddleCenter, MiddleRight,
        LowerLeft, LowerCenter, LowerRight
    };
    
    /**
     * @brief 文本溢出处理
     */
    enum class Overflow {
        Overflow,      // 溢出
        HorizontalOverflow, // 水平溢出
        VerticalOverflow,   // 垂直溢出
        Truncate       // 截断
    };
    
    Text();
    ~Text() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // Text properties
    const std::string& GetText() const { return text_; }
    void SetText(const std::string& text) { text_ = text; }
    
    Math::Color GetColor() const { return color_; }
    void SetColor(const Math::Color& color) { color_ = color; }
    
    int GetFontSize() const { return fontSize_; }
    void SetFontSize(int size) { fontSize_ = size; }
    
    Alignment GetAlignment() const { return alignment_; }
    void SetAlignment(Alignment align) { alignment_ = align; }
    
    Overflow GetOverflow() const { return overflow_; }
    void SetOverflow(Overflow overflow) { overflow_ = overflow; }
    
    bool GetBestFit() const { return bestFit_; }
    void SetBestFit(bool fit) { bestFit_ = fit; }
    
    int GetMinSize() const { return minSize_; }
    void SetMinSize(int size) { minSize_ = size; }
    
    int GetMaxSize() const { return maxSize_; }
    void SetMaxSize(int size) { maxSize_ = size; }
    
    bool GetRichText() const { return richText_; }
    void SetRichText(bool rich) { richText_ = rich; }
    
    // Render text
    void Render() override;

private:
    std::string text_;
    Math::Color color_ = Math::Color::black();
    int fontSize_ = 14;
    Alignment alignment_ = Alignment::MiddleLeft;
    Overflow overflow_ = Overflow::Overflow;
    bool bestFit_ = false;
    int minSize_ = 10;
    int maxSize_ = 40;
    bool richText_ = false;
    
    // Font asset (TODO: implement Font asset type)
    void* font_ = nullptr;
    
    // Render implementation
    void RenderText();
    
    /**
     * @brief Calculate text width
     */
    double CalculateTextWidth() const;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
