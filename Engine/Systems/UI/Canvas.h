#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector2d.h"
#include "../../Core/Math/Matrix4d.h"
#include <memory>

namespace Engine {
namespace Systems {
namespace UI {

/**
 * @brief Canvas - UI画布组件
 * 
 * 类似于Unity的Canvas组件，管理UI元素的渲染和布局
 */
class Canvas : public Core::Component {
public:
    /**
     * @brief Canvas渲染模式
     */
    enum class RenderMode {
        ScreenSpaceOverlay,    // 屏幕空间覆盖（最上层）
        ScreenSpaceCamera,     // 屏幕空间相机（指定相机）
        WorldSpace             // 世界空间（3D空间中的UI）
    };
    
    /**
     * @brief Canvas缩放模式
     */
    enum class ScaleMode {
        ConstantPixelSize,     // 恒定像素大小
        ScaleWithScreenSize,   // 随屏幕大小缩放
        ConstantPhysicalSize   // 恒定物理大小
    };
    
    Canvas();
    ~Canvas() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    // Canvas properties
    RenderMode GetRenderMode() const { return renderMode_; }
    void SetRenderMode(RenderMode mode) { renderMode_ = mode; }
    
    ScaleMode GetScaleMode() const { return scaleMode_; }
    void SetScaleMode(ScaleMode mode) { scaleMode_ = mode; }
    
    // Screen Space Camera mode
    class Camera* GetRenderCamera() const { return renderCamera_; }
    void SetRenderCamera(class Camera* camera) { renderCamera_ = camera; }
    
    // Scale settings
    double GetReferenceResolutionX() const { return referenceResolution_.x; }
    double GetReferenceResolutionY() const { return referenceResolution_.y; }
    void SetReferenceResolution(double x, double y) {
        referenceResolution_.x = x;
        referenceResolution_.y = y;
    }
    
    double GetMatchWidthOrHeight() const { return matchWidthOrHeight_; }
    void SetMatchWidthOrHeight(double value) { matchWidthOrHeight_ = value; }
    
    // Canvas size (in world units for WorldSpace, pixels for ScreenSpace)
    Math::Vector2d GetCanvasSize() const { return canvasSize_; }
    void SetCanvasSize(const Math::Vector2d& size) { canvasSize_ = size; }
    
    // Scale factor (calculated based on screen size and scale mode)
    double GetScaleFactor() const { return scaleFactor_; }
    
    // Get canvas transform matrix
    Math::Matrix4d GetCanvasMatrix() const;
    
    // Sorting order (higher = rendered later)
    int GetSortingOrder() const { return sortingOrder_; }
    void SetSortingOrder(int order) { sortingOrder_ = order; }
    
    // Update canvas (recalculate scale factor, etc.)
    void UpdateCanvas();

private:
    RenderMode renderMode_ = RenderMode::ScreenSpaceOverlay;
    ScaleMode scaleMode_ = ScaleMode::ScaleWithScreenSize;
    
    // Screen Space Camera mode
    class Camera* renderCamera_ = nullptr;
    
    // Scale settings
    Math::Vector2d referenceResolution_ = Math::Vector2d(1920.0, 1080.0);
    double matchWidthOrHeight_ = 0.0; // 0 = match width, 1 = match height, 0.5 = match both
    
    // Canvas size
    Math::Vector2d canvasSize_ = Math::Vector2d::zero;
    
    // Calculated scale factor
    double scaleFactor_ = 1.0;
    
    // Sorting order
    int sortingOrder_ = 0;
    
    // Update scale factor based on screen size
    void UpdateScaleFactor();
};

} // namespace UI
} // namespace Systems
} // namespace Engine
