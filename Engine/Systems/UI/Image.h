#pragma once

#include "CanvasRenderer.h"
#include "../../Core/Math/Color.h"
#include "../../Core/Math/Vector2d.h"
#include <memory>

namespace Engine {
namespace Systems {
namespace UI {

// Forward declaration
class Texture2D;

/**
 * @brief Image - 图片组件
 * 
 * 类似于Unity的Image组件，用于显示图片
 */
class Image : public CanvasRenderer {
public:
    /**
     * @brief 图片类型
     */
    enum class Type {
        Simple,        // 简单图片
        Sliced,        // 九宫格切片
        Tiled,         // 平铺
        Filled         // 填充（进度条等）
    };
    
    /**
     * @brief 填充方法（用于Filled类型）
     */
    enum class FillMethod {
        Horizontal,
        Vertical,
        Radial90,
        Radial180,
        Radial360
    };
    
    Image();
    ~Image() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // Image properties
    void SetSprite(Texture2D* sprite) { sprite_ = sprite; }
    Texture2D* GetSprite() const { return sprite_; }
    
    Type GetImageType() const { return type_; }
    void SetImageType(Type type) { type_ = type; }
    
    Math::Color GetColor() const { return color_; }
    void SetColor(const Math::Color& color) { color_ = color; }
    
    // Fill amount (0.0 to 1.0)
    double GetFillAmount() const { return fillAmount_; }
    void SetFillAmount(double amount) { fillAmount_ = std::clamp(amount, 0.0, 1.0); }
    
    FillMethod GetFillMethod() const { return fillMethod_; }
    void SetFillMethod(FillMethod method) { fillMethod_ = method; }
    
    // Preserve aspect ratio
    bool GetPreserveAspect() const { return preserveAspect_; }
    void SetPreserveAspect(bool preserve) { preserveAspect_ = preserve; }
    
    // Render image
    void Render() override;

private:
    Texture2D* sprite_ = nullptr;
    Type type_ = Type::Simple;
    Math::Color color_ = Math::Color::white();
    double fillAmount_ = 1.0;
    FillMethod fillMethod_ = FillMethod::Horizontal;
    bool preserveAspect_ = false;
    
    // Render implementation
    void RenderSimple();
    void RenderSliced();
    void RenderTiled();
    void RenderFilled();
};

} // namespace UI
} // namespace Systems
} // namespace Engine
