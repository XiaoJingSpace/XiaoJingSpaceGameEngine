#pragma once

#include "EditorAPI.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include "../../Core/Math/Matrix4d.h"
#include <imgui.h>

// Forward declaration
namespace ImGuizmo {
    enum OPERATION;
    enum MODE;
}

namespace Engine {
namespace UI {

/**
 * @brief ImGuizmo Wrapper
 * 
 * Wraps ImGuizmo library for Unity-style gizmo operations.
 * Falls back to custom Gizmo implementation if ImGuizmo is not available.
 */
class ImGuizmoWrapper {
public:
    enum class Operation {
        Translate = 0,
        Rotate = 1,
        Scale = 2,
        None = 3
    };
    
    enum class Mode {
        Local = 0,
        World = 1
    };
    
    ImGuizmoWrapper();
    ~ImGuizmoWrapper() = default;
    
    /**
     * @brief Check if ImGuizmo is available
     */
    bool IsAvailable() const { return imguizmoAvailable_; }
    
    /**
     * @brief Begin gizmo frame (call before rendering gizmo)
     */
    void BeginFrame();
    
    /**
     * @brief Set draw list for gizmo rendering
     */
    void SetDrawList(ImDrawList* drawList);
    
    /**
     * @brief Enable/disable gizmo
     */
    void SetEnabled(bool enabled) { enabled_ = enabled; }
    
    /**
     * @brief Set gizmo operation
     */
    void SetOperation(Operation op) { operation_ = op; }
    
    /**
     * @brief Set gizmo mode (Local/World)
     */
    void SetMode(Mode mode) { mode_ = mode; }
    
    /**
     * @brief Set rect for gizmo rendering
     */
    void SetRect(float x, float y, float width, float height);
    
    /**
     * @brief Manipulate transform using gizmo
     * @param transform Matrix to manipulate (4x4, column-major)
     * @param viewMatrix View matrix (4x4, column-major)
     * @param projMatrix Projection matrix (4x4, column-major)
     * @return true if gizmo was used
     */
    bool Manipulate(double* transform, const double* viewMatrix, const double* projMatrix);
    
    /**
     * @brief Check if gizmo is being used
     */
    bool IsUsing() const;
    
    /**
     * @brief Check if gizmo is over (hovered)
     */
    bool IsOver() const;
    
    /**
     * @brief Get operation from ImGuizmo
     */
    Operation GetOperation() const { return operation_; }
    
    /**
     * @brief Get mode from ImGuizmo
     */
    Mode GetMode() const { return mode_; }

private:
    bool imguizmoAvailable_ = false;
    bool enabled_ = true;
    Operation operation_ = Operation::Translate;
    Mode mode_ = Mode::Local;
    
    float rectX_ = 0.0f;
    float rectY_ = 0.0f;
    float rectWidth_ = 0.0f;
    float rectHeight_ = 0.0f;
    
    // Convert operation enum
    int ToImGuizmoOperation(Operation op) const;
    
    // Convert mode enum
    int ToImGuizmoMode(Mode mode) const;
};

} // namespace UI
} // namespace Engine
