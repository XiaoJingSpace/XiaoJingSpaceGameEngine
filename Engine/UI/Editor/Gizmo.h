#pragma once

#include "EditorAPI.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include "../../Core/Math/Matrix4d.h"
#include <imgui.h>

namespace Engine {
namespace UI {

/**
 * @brief Gizmo tool for Scene View
 * 
 * Provides Unity-style gizmo for manipulating objects
 */
class Gizmo {
public:
    enum class Operation {
        Translate,
        Rotate,
        Scale,
        None
    };
    
    enum class Mode {
        Local,
        Global
    };
    
    Gizmo();
    ~Gizmo() = default;
    
    /**
     * @brief Render gizmo
     * @param targetId Target entity ID
     * @param operation Gizmo operation type
     * @param mode Local or Global mode
     * @param viewMatrix View matrix from Scene View camera
     * @param projMatrix Projection matrix from Scene View camera
     * @param viewportWidth Viewport width in pixels
     * @param viewportHeight Viewport height in pixels
     */
    bool Render(EntityID targetId, Operation operation, Mode mode, 
                const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix,
                int viewportWidth, int viewportHeight);
    
    /**
     * @brief Check if gizmo is being used
     */
    bool IsUsing() const { return isUsing_; }
    
    /**
     * @brief Get gizmo operation
     */
    Operation GetOperation() const { return operation_; }
    
    /**
     * @brief Set gizmo operation
     */
    void SetOperation(Operation op) { operation_ = op; }

private:
    Operation operation_ = Operation::Translate;
    Mode mode_ = Mode::Local;
    bool isUsing_ = false;
    
    // Gizmo state
    EntityID targetId_ = 0;
    Math::Vector3d gizmoPosition_;
    Math::Quaterniond gizmoRotation_;
    Math::Vector3d gizmoScale_ = Math::Vector3d::one;
    
    // Interaction state
    bool isDragging_ = false;
    int selectedAxis_ = -1;  // 0=X, 1=Y, 2=Z, -1=None
    Math::Vector3d dragStartPos_;  // World position when drag started
    Math::Vector3d lastMouseWorldPos_;  // Last mouse position in world space
    
    // Undo state
    Math::Vector3d dragStartTransformPos_;
    Math::Quaterniond dragStartTransformRot_;
    Math::Vector3d dragStartTransformScale_;
    bool hasUndoState_ = false;
    
    // Helper methods
    void RenderTranslateGizmo(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix);
    void RenderRotateGizmo(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix);
    void RenderScaleGizmo(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix);
    
    bool HandleTranslateInteraction(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix);
    bool HandleRotateInteraction(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix);
    bool HandleScaleInteraction(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix);
    
    Math::Vector3d ScreenToWorld(const Math::Vector3d& screenPos, const Math::Matrix4d& viewProjMatrix);
    Math::Vector3d WorldToScreen(const Math::Vector3d& worldPos, const Math::Matrix4d& viewProjMatrix);
    
    /**
     * @brief Get axis direction in world space
     */
    Math::Vector3d GetAxisDirection(int axis) const; // 0=X, 1=Y, 2=Z
    
    /**
     * @brief Get viewport dimensions (for coordinate conversion)
     */
    void GetViewportDimensions(int& width, int& height) const;
    
    /**
     * @brief Calculate distance from point to line segment
     */
    double DistanceToLine(const Math::Vector3d& point, const Math::Vector3d& lineStart, const Math::Vector3d& lineEnd) const;
    
    // Viewport dimensions (set by SceneViewPanel)
    int viewportWidth_ = 1920;
    int viewportHeight_ = 1080;
};

} // namespace UI
} // namespace Engine
