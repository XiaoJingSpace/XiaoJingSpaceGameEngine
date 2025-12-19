#include "Canvas.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "../../Systems/Rendering/Camera.h"
#include "../../Platform/PlatformManager.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace UI {

Canvas::Canvas() {
}

Canvas::~Canvas() {
}

ECS::ComponentTypeId Canvas::GetTypeId() const {
    return ECS::GetComponentTypeId<Canvas>();
}

void Canvas::OnCreate() {
    UpdateCanvas();
}

void Canvas::OnDestroy() {
}

void Canvas::Update(double deltaTime) {
    // Update canvas if screen size changed
    static Math::Vector2d lastScreenSize = Math::Vector2d::zero;
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (platform) {
        uint32_t width, height;
        platform->GetWindowSize(width, height);
        Math::Vector2d currentScreenSize(static_cast<double>(width), static_cast<double>(height));
        
        if (currentScreenSize.x != lastScreenSize.x || currentScreenSize.y != lastScreenSize.y) {
            UpdateCanvas();
            lastScreenSize = currentScreenSize;
        }
    }
}

void Canvas::UpdateCanvas() {
    UpdateScaleFactor();
    
    // Update canvas size based on render mode
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (platform) {
        uint32_t width, height;
        platform->GetWindowSize(width, height);
        
        if (renderMode_ == RenderMode::ScreenSpaceOverlay || 
            renderMode_ == RenderMode::ScreenSpaceCamera) {
            canvasSize_.x = static_cast<double>(width);
            canvasSize_.y = static_cast<double>(height);
        } else {
            // World Space - use Transform scale or default size
            auto* gameObject = GetGameObject();
            if (gameObject) {
                auto* transform = gameObject->GetTransform();
                if (transform) {
                    canvasSize_.x = transform->localScale.x;
                    canvasSize_.y = transform->localScale.y;
                }
            }
        }
    }
}

void Canvas::UpdateScaleFactor() {
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform) {
        scaleFactor_ = 1.0;
        return;
    }
    
    uint32_t screenWidth, screenHeight;
    platform->GetWindowSize(screenWidth, screenHeight);
    
    switch (scaleMode_) {
        case ScaleMode::ConstantPixelSize:
            scaleFactor_ = 1.0;
            break;
            
        case ScaleMode::ScaleWithScreenSize: {
            double screenWidthD = static_cast<double>(screenWidth);
            double screenHeightD = static_cast<double>(screenHeight);
            
            // Calculate scale based on match width or height
            double scaleX = screenWidthD / referenceResolution_.x;
            double scaleY = screenHeightD / referenceResolution_.y;
            
            // Interpolate between width and height scale
            double scale = scaleX * (1.0 - matchWidthOrHeight_) + scaleY * matchWidthOrHeight_;
            scaleFactor_ = scale;
            break;
        }
        
        case ScaleMode::ConstantPhysicalSize:
            // TODO: Implement DPI-based scaling
            scaleFactor_ = 1.0;
            break;
    }
}

Math::Matrix4d Canvas::GetCanvasMatrix() const {
    Math::Matrix4d matrix = Math::Matrix4d::identity;
    
    switch (renderMode_) {
        case RenderMode::ScreenSpaceOverlay: {
            // Screen space overlay - no transform needed
            break;
        }
        
        case RenderMode::ScreenSpaceCamera: {
            if (renderCamera_) {
                // Use camera's view-projection matrix
                matrix = renderCamera_->GetProjectionMatrix() * renderCamera_->GetViewMatrix();
            }
            break;
        }
        
        case RenderMode::WorldSpace: {
            // Use GameObject's Transform
            auto* gameObject = GetGameObject();
            if (gameObject) {
                auto* transform = gameObject->GetTransform();
                if (transform) {
                    matrix = transform->GetLocalToWorldMatrix();
                }
            }
            break;
        }
    }
    
    return matrix;
}

} // namespace UI
} // namespace Systems
} // namespace Engine
