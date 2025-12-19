#include "Camera.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Math/Matrix4d.h"
#include <cmath>

namespace Engine {
namespace Systems {
namespace Rendering {

Camera::Camera() {
}

Camera::~Camera() {
    OnDestroy();
}

void Camera::SetFieldOfView(float fov) {
    m_fieldOfView = std::max(1.0f, std::min(179.0f, fov));
}

void Camera::SetOrthographicSize(float size) {
    m_orthographicSize = std::max(0.1f, size);
}

void Camera::SetNearPlane(float nearPlane) {
    m_nearPlane = std::max(0.01f, nearPlane);
}

void Camera::SetFarPlane(float farPlane) {
    m_farPlane = std::max(m_nearPlane + 0.1f, farPlane);
}

void Camera::SetProjectionType(ProjectionType type) {
    m_projectionType = type;
}

void Camera::GetViewportRect(float& x, float& y, float& width, float& height) const {
    x = m_viewportX;
    y = m_viewportY;
    width = m_viewportWidth;
    height = m_viewportHeight;
}

void Camera::SetViewportRect(float x, float y, float width, float height) {
    m_viewportX = std::max(0.0f, std::min(1.0f, x));
    m_viewportY = std::max(0.0f, std::min(1.0f, y));
    m_viewportWidth = std::max(0.0f, std::min(1.0f, width));
    m_viewportHeight = std::max(0.0f, std::min(1.0f, height));
}

Math::Matrix4d Camera::GetViewMatrix() const {
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return Math::Matrix4d::identity();
    }
    
    auto* transform = gameObject->GetTransform();
    if (!transform) {
        return Math::Matrix4d::identity();
    }
    
    Math::Vector3d position = transform->GetWorldPosition();
    Math::Quaterniond rotation = transform->GetWorldRotation();
    
    // Create view matrix (inverse of transform)
    Math::Matrix4d translation = Math::Matrix4d::Translate(-position);
    Math::Matrix4d rotationMatrix = Math::Matrix4d::Rotate(rotation.Conjugate());
    
    return rotationMatrix * translation;
}

Math::Matrix4d Camera::GetProjectionMatrix(float aspectRatio) const {
    if (m_projectionType == ProjectionType::Perspective) {
        // Perspective projection
        float fovRad = m_fieldOfView * 3.14159f / 180.0f;
        float f = 1.0f / std::tan(fovRad * 0.5f);
        
        Math::Matrix4d proj;
        proj.m[0][0] = f / aspectRatio;
        proj.m[1][1] = f;
        proj.m[2][2] = (m_farPlane + m_nearPlane) / (m_nearPlane - m_farPlane);
        proj.m[2][3] = -1.0;
        proj.m[3][2] = (2.0 * m_farPlane * m_nearPlane) / (m_nearPlane - m_farPlane);
        return proj;
    } else {
        // Orthographic projection
        float right = m_orthographicSize * aspectRatio;
        float left = -right;
        float top = m_orthographicSize;
        float bottom = -top;
        
        Math::Matrix4d proj;
        proj.m[0][0] = 2.0 / (right - left);
        proj.m[1][1] = 2.0 / (top - bottom);
        proj.m[2][2] = -2.0 / (m_farPlane - m_nearPlane);
        proj.m[3][0] = -(right + left) / (right - left);
        proj.m[3][1] = -(top + bottom) / (top - bottom);
        proj.m[3][2] = -(m_farPlane + m_nearPlane) / (m_farPlane - m_nearPlane);
        proj.m[3][3] = 1.0;
        return proj;
    }
}

void Camera::SetRenderTarget(Renderer::IRenderTarget* target) {
    m_renderTarget = target;
}

void Camera::OnCreate() {
    Core::Component::OnCreate();
}

void Camera::OnDestroy() {
    m_renderTarget = nullptr;
    Core::Component::OnDestroy();
}

} // namespace Rendering
} // namespace Systems
} // namespace Engine
