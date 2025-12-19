#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include "../../Core/Math/Matrix4d.h"
#include <cstdint>

namespace Engine {
namespace Renderer {
    class IRenderTarget;
}

namespace Systems {
namespace Rendering {

/**
 * @brief Camera Component
 * 
 * Unity-style Camera component
 */
class Camera : public Core::Component {
public:
    enum class ProjectionType {
        Perspective,
        Orthographic
    };
    
    Camera();
    ~Camera() override;
    
    /**
     * @brief Get field of view (for perspective)
     */
    float GetFieldOfView() const { return m_fieldOfView; }
    
    /**
     * @brief Set field of view
     */
    void SetFieldOfView(float fov);
    
    /**
     * @brief Get orthographic size (for orthographic)
     */
    float GetOrthographicSize() const { return m_orthographicSize; }
    
    /**
     * @brief Set orthographic size
     */
    void SetOrthographicSize(float size);
    
    /**
     * @brief Get near plane
     */
    float GetNearPlane() const { return m_nearPlane; }
    
    /**
     * @brief Set near plane
     */
    void SetNearPlane(float nearPlane);
    
    /**
     * @brief Get far plane
     */
    float GetFarPlane() const { return m_farPlane; }
    
    /**
     * @brief Set far plane
     */
    void SetFarPlane(float farPlane);
    
    /**
     * @brief Get projection type
     */
    ProjectionType GetProjectionType() const { return m_projectionType; }
    
    /**
     * @brief Set projection type
     */
    void SetProjectionType(ProjectionType type);
    
    /**
     * @brief Get viewport rect (normalized 0-1)
     */
    void GetViewportRect(float& x, float& y, float& width, float& height) const;
    
    /**
     * @brief Set viewport rect
     */
    void SetViewportRect(float x, float y, float width, float height);
    
    /**
     * @brief Get view matrix
     */
    Math::Matrix4d GetViewMatrix() const;
    
    /**
     * @brief Get projection matrix
     */
    Math::Matrix4d GetProjectionMatrix(float aspectRatio) const;
    
    /**
     * @brief Get render target
     */
    Renderer::IRenderTarget* GetRenderTarget() const { return m_renderTarget; }
    
    /**
     * @brief Set render target (nullptr = screen)
     */
    void SetRenderTarget(Renderer::IRenderTarget* target);
    
    /**
     * @brief Get depth
     */
    int GetDepth() const { return m_depth; }
    
    /**
     * @brief Set depth (for sorting cameras)
     */
    void SetDepth(int depth) { m_depth = depth; }

protected:
    void OnCreate() override;
    void OnDestroy() override;

private:
    ProjectionType m_projectionType = ProjectionType::Perspective;
    float m_fieldOfView = 60.0f;
    float m_orthographicSize = 5.0f;
    float m_nearPlane = 0.1f;
    float m_farPlane = 1000.0f;
    
    float m_viewportX = 0.0f;
    float m_viewportY = 0.0f;
    float m_viewportWidth = 1.0f;
    float m_viewportHeight = 1.0f;
    
    Renderer::IRenderTarget* m_renderTarget = nullptr;
    int m_depth = 0;
};

} // namespace Rendering
} // namespace Systems
} // namespace Engine
