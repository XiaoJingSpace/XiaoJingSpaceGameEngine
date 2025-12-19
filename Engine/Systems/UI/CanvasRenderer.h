#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector2d.h"
#include "../../Core/Math/Color.h"
#include "../../Core/Math/Vector2d.h"
#include <vector>

namespace Engine {
namespace Systems {
namespace UI {

/**
 * @brief CanvasRenderer - UI画布渲染器
 * 
 * 类似于Unity的CanvasRenderer，负责渲染UI图形
 */
class CanvasRenderer : public Core::Component {
public:
    CanvasRenderer();
    ~CanvasRenderer() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    /**
     * @brief 设置颜色
     */
    void SetColor(const Math::Color& color) { color_ = color; }
    Math::Color GetColor() const { return color_; }
    
    /**
     * @brief 设置透明度
     */
    void SetAlpha(double alpha) { 
        color_.a = static_cast<float>(alpha);
    }
    double GetAlpha() const { return static_cast<double>(color_.a); }
    
    /**
     * @brief 是否启用裁剪
     */
    bool GetCull() const { return cull_; }
    void SetCull(bool cull) { cull_ = cull; }
    
    /**
     * @brief 获取材质
     */
    void* GetMaterial() const { return material_; }
    void SetMaterial(void* material) { material_ = material; }
    
    /**
     * @brief 添加三角形（用于自定义图形）
     */
    void AddTriangle(const Math::Vector2d& v0, const Math::Vector2d& v1, const Math::Vector2d& v2);
    
    /**
     * @brief 清除所有三角形
     */
    void Clear();
    
    /**
     * @brief 渲染UI（由渲染系统调用）
     */
    void Render();

private:
    Math::Color color_ = Math::Color::white;
    bool cull_ = false;
    void* material_ = nullptr;
    
    // Triangle data for custom shapes
    struct Triangle {
        Math::Vector2d v0, v1, v2;
    };
    std::vector<Triangle> triangles_;
    
    // Render implementation
    void RenderTriangles();
};

} // namespace UI
} // namespace Systems
} // namespace Engine
