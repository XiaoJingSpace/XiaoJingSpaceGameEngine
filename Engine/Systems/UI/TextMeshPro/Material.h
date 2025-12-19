#pragma once

#include "../../../Core/Math/Color.h"
#include "../../../Core/Math/Vector2d.h"
#include <string>
#include <memory>

namespace Engine {
namespace Systems {
namespace UI {
namespace TextMeshPro {

/**
 * @brief 文本效果类型
 */
enum class TextEffectType {
    None,
    Shadow,
    Outline,
    Glow,
    Underline,
    Strikethrough
};

/**
 * @brief TextMeshPro Material - 文本材质
 * 
 * 类似于Unity的TextMeshPro Material，用于控制文本渲染效果
 */
class Material {
public:
    Material();
    ~Material();
    
    /**
     * @brief 基础颜色
     */
    Math::Color GetColor() const { return color_; }
    void SetColor(const Math::Color& color) { color_ = color; }
    
    /**
     * @brief 是否启用面剔除
     */
    bool GetCull() const { return cull_; }
    void SetCull(bool cull) { cull_ = cull; }
    
    /**
     * @brief 是否启用深度测试
     */
    bool GetDepthTest() const { return depthTest_; }
    void SetDepthTest(bool test) { depthTest_ = test; }
    
    /**
     * @brief 是否启用深度写入
     */
    bool GetDepthWrite() const { return depthWrite_; }
    void SetDepthWrite(bool write) { depthWrite_ = write; }
    
    /**
     * @brief 混合模式
     */
    enum class BlendMode {
        Alpha,
        Additive,
        Multiply,
        Screen
    };
    
    BlendMode GetBlendMode() const { return blendMode_; }
    void SetBlendMode(BlendMode mode) { blendMode_ = mode; }
    
    // ========== 文本效果 ==========
    
    /**
     * @brief 阴影效果
     */
    bool GetShadowEnabled() const { return shadowEnabled_; }
    void SetShadowEnabled(bool enabled) { shadowEnabled_ = enabled; }
    
    Math::Color GetShadowColor() const { return shadowColor_; }
    void SetShadowColor(const Math::Color& color) { shadowColor_ = color; }
    
    Math::Vector2d GetShadowOffset() const { return shadowOffset_; }
    void SetShadowOffset(const Math::Vector2d& offset) { shadowOffset_ = offset; }
    
    double GetShadowSoftness() const { return shadowSoftness_; }
    void SetShadowSoftness(double softness) { shadowSoftness_ = softness; }
    
    /**
     * @brief 轮廓效果
     */
    bool GetOutlineEnabled() const { return outlineEnabled_; }
    void SetOutlineEnabled(bool enabled) { outlineEnabled_ = enabled; }
    
    Math::Color GetOutlineColor() const { return outlineColor_; }
    void SetOutlineColor(const Math::Color& color) { outlineColor_ = color; }
    
    double GetOutlineWidth() const { return outlineWidth_; }
    void SetOutlineWidth(double width) { outlineWidth_ = width; }
    
    /**
     * @brief 发光效果
     */
    bool GetGlowEnabled() const { return glowEnabled_; }
    void SetGlowEnabled(bool enabled) { glowEnabled_ = enabled; }
    
    Math::Color GetGlowColor() const { return glowColor_; }
    void SetGlowColor(const Math::Color& color) { glowColor_ = color; }
    
    double GetGlowPower() const { return glowPower_; }
    void SetGlowPower(double power) { glowPower_ = power; }
    
    /**
     * @brief 下划线
     */
    bool GetUnderlineEnabled() const { return underlineEnabled_; }
    void SetUnderlineEnabled(bool enabled) { underlineEnabled_ = enabled; }
    
    Math::Color GetUnderlineColor() const { return underlineColor_; }
    void SetUnderlineColor(const Math::Color& color) { underlineColor_ = color; }
    
    /**
     * @brief 删除线
     */
    bool GetStrikethroughEnabled() const { return strikethroughEnabled_; }
    void SetStrikethroughEnabled(bool enabled) { strikethroughEnabled_ = enabled; }
    
    Math::Color GetStrikethroughColor() const { return strikethroughColor_; }
    void SetStrikethroughColor(const Math::Color& color) { strikethroughColor_ = color; }
    
    /**
     * @brief 获取底层渲染材质
     */
    void* GetRenderMaterial() const { return renderMaterial_; }
    void SetRenderMaterial(void* material) { renderMaterial_ = material; }

private:
    Math::Color color_ = Math::Color::white();
    bool cull_ = false;
    bool depthTest_ = true;
    bool depthWrite_ = false;
    BlendMode blendMode_ = BlendMode::Alpha;
    
    // 阴影
    bool shadowEnabled_ = false;
    Math::Color shadowColor_ = Math::Color::black();
    Math::Vector2d shadowOffset_ = Math::Vector2d(1.0, -1.0);
    double shadowSoftness_ = 0.0;
    
    // 轮廓
    bool outlineEnabled_ = false;
    Math::Color outlineColor_ = Math::Color::black();
    double outlineWidth_ = 0.2;
    
    // 发光
    bool glowEnabled_ = false;
    Math::Color glowColor_ = Math::Color::white();
    double glowPower_ = 2.0;
    
    // 下划线
    bool underlineEnabled_ = false;
    Math::Color underlineColor_ = Math::Color::white();
    
    // 删除线
    bool strikethroughEnabled_ = false;
    Math::Color strikethroughColor_ = Math::Color::white();
    
    // 底层渲染材质
    void* renderMaterial_ = nullptr;
};

} // namespace TextMeshPro
} // namespace UI
} // namespace Systems
} // namespace Engine
