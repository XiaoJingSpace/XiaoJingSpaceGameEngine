#pragma once

#include "CanvasRenderer.h"
#include "../../Core/Math/Color.h"

namespace Engine {
namespace Systems {
namespace UI {

// Forward declarations
class Image;

/**
 * @brief Panel - 面板组件
 * 
 * 类似于Unity的Panel组件，用于UI容器和背景
 */
class Panel : public CanvasRenderer {
public:
    Panel();
    ~Panel() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // Panel properties
    Math::Color GetColor() const { return color_; }
    void SetColor(const Math::Color& color);
    
    // Render panel
    void Render() override;

private:
    Math::Color color_ = Math::Color(0.2f, 0.2f, 0.2f, 0.8f);
    
    Image* backgroundImage_ = nullptr;
    
    // Get background image component
    Image* GetBackgroundImage() const;
    
    // Update background image
    void UpdateBackground();
};

} // namespace UI
} // namespace Systems
} // namespace Engine
