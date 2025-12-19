#pragma once

#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include "../../Core/Math/Matrix4d.h"
#include "../../Core/Math/Color.h"
#include <vector>
#include <functional>

namespace Engine {
namespace UI {

/**
 * @brief Handles System
 * 
 * Unity-style Handles for scene view interaction and drawing
 * Similar to Unity's Handles class
 */
class Handles {
public:
    /**
     * @brief Set color for handles
     */
    static void SetColor(const Math::Color& color);
    
    /**
     * @brief Get current color
     */
    static Math::Color GetColor();
    
    /**
     * @brief Position handle (3D position manipulator)
     * @param position Current position (modified by handle)
     * @param rotation Rotation for local space
     * @return True if position was modified
     */
    static bool PositionHandle(Math::Vector3d& position, const Math::Quaterniond& rotation = Math::Quaterniond::identity);
    
    /**
     * @brief Rotation handle (3D rotation manipulator)
     * @param rotation Current rotation (modified by handle)
     * @param position Position of rotation handle
     * @return True if rotation was modified
     */
    static bool RotationHandle(Math::Quaterniond& rotation, const Math::Vector3d& position);
    
    /**
     * @brief Scale handle (3D scale manipulator)
     * @param scale Current scale (modified by handle)
     * @param position Position of scale handle
     * @param rotation Rotation for local space
     * @return True if scale was modified
     */
    static bool ScaleHandle(Math::Vector3d& scale, const Math::Vector3d& position, const Math::Quaterniond& rotation = Math::Quaterniond::identity);
    
    /**
     * @brief Free move handle (free movement in all directions)
     * @param position Current position (modified by handle)
     * @param rotation Rotation for local space
     * @param size Handle size
     * @return True if position was modified
     */
    static bool FreeMoveHandle(Math::Vector3d& position, const Math::Quaterniond& rotation, float size);
    
    /**
     * @brief Draw wire arc
     * @param center Arc center
     * @param normal Normal vector (rotation axis)
     * @param from Start direction
     * @param angle Arc angle in degrees
     * @param radius Arc radius
     */
    static void DrawWireArc(const Math::Vector3d& center, const Math::Vector3d& normal, 
                           const Math::Vector3d& from, float angle, float radius);
    
    /**
     * @brief Draw solid arc
     * @param center Arc center
     * @param normal Normal vector (rotation axis)
     * @param from Start direction
     * @param angle Arc angle in degrees
     * @param radius Arc radius
     */
    static void DrawSolidArc(const Math::Vector3d& center, const Math::Vector3d& normal,
                            const Math::Vector3d& from, float angle, float radius);
    
    /**
     * @brief Draw label at position
     * @param position World position
     * @param text Label text
     */
    static void Label(const Math::Vector3d& position, const std::string& text);
    
    /**
     * @brief Draw Bezier curve
     * @param startPosition Start point
     * @param endPosition End point
     * @param startTangent Start tangent
     * @param endTangent End tangent
     */
    static void DrawBezier(const Math::Vector3d& startPosition, const Math::Vector3d& endPosition,
                          const Math::Vector3d& startTangent, const Math::Vector3d& endTangent);
    
    /**
     * @brief Draw polyline
     * @param points Points to connect
     */
    static void DrawPolyLine(const std::vector<Math::Vector3d>& points);
    
    /**
     * @brief Draw anti-aliased polyline
     * @param points Points to connect
     */
    static void DrawAAPolyLine(const std::vector<Math::Vector3d>& points);
    
    /**
     * @brief Set matrix for handles (local space)
     */
    static void SetMatrix(const Math::Matrix4d& matrix);
    
    /**
     * @brief Get current matrix
     */
    static Math::Matrix4d GetMatrix();
    
    /**
     * @brief Push matrix (for nested transforms)
     */
    static void PushMatrix();
    
    /**
     * @brief Pop matrix
     */
    static void PopMatrix();
    
    /**
     * @brief Set view and projection matrices (for rendering)
     */
    static void SetViewProjectionMatrix(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix);
    
    /**
     * @brief Set viewport dimensions
     */
    static void SetViewport(int x, int y, int width, int height);

    /**
     * @brief Rect handle (for RectTransform)
     * @param rect Current rect (modified by handle)
     * @param position Position of rect center
     * @param rotation Rotation for local space
     * @return True if rect was modified
     */
    static bool RectHandle(Math::Rect& rect, const Math::Vector3d& position, const Math::Quaterniond& rotation = Math::Quaterniond::identity);

private:
    static Math::Color currentColor_;
    static Math::Matrix4d currentMatrix_;
    static std::vector<Math::Matrix4d> matrixStack_;
    static Math::Matrix4d viewMatrix_;
    static Math::Matrix4d projMatrix_;
    static int viewportX_, viewportY_, viewportWidth_, viewportHeight_;
    
    // Mouse interaction state
    static bool isDragging_;
    static int activeHandleAxis_; // -1 = none, 0 = X, 1 = Y, 2 = Z, 3 = all axes
    static Math::Vector3d dragStartPos_;
    static Math::Vector3d dragStartWorldPos_;
    
    // Helper methods
    static Math::Vector3d WorldToScreen(const Math::Vector3d& worldPos);
    static Math::Vector3d ScreenToWorld(const Math::Vector3d& screenPos, double depth);
    static bool IsPointInViewport(const Math::Vector3d& screenPos);
    
    // Handle interaction helpers
    static bool HandleAxisInteraction(const Math::Vector3d& position, const Math::Vector3d& axis, 
                                      double& value, float handleSize);
    static bool HandlePlaneInteraction(const Math::Vector3d& position, const Math::Vector3d& normal,
                                       Math::Vector3d& offset);
    static bool IsMouseOverHandle(const Math::Vector3d& screenPos, float handleSize);
    static Math::Vector3d GetMouseDeltaWorld(const Math::Vector3d& axis);
};

} // namespace UI
} // namespace Engine
