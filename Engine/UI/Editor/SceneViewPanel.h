#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <memory>

// Forward declaration for ImGui
struct ImVec2;

// Include Engine headers AFTER standard library
#include "EditorAPI.h"

namespace Engine {
namespace UI {

// Use EntityID from EditorAPI
using EntityID = EditorAPI::EntityID;

/**
 * @brief Scene View Panel
 * 
 * Displays 3D scene view for editing (similar to Unity Scene View).
 * Supports camera controls, gizmo manipulation, and scene navigation.
 */
class SceneViewPanel {
public:
    SceneViewPanel();
    ~SceneViewPanel() = default;
    
    /**
     * @brief Render the Scene View panel
     */
    void Render();
    
    /**
     * @brief Set panel title
     */
    void SetTitle(const std::string& title) { title_ = title; }
    
    /**
     * @brief Get panel title
     */
    const std::string& GetTitle() const { return title_; }
    
    /**
     * @brief Get viewport size (for rendering)
     */
    void GetViewportSize(int* width, int* height) const;
    
    /**
     * @brief Get viewport position (for rendering)
     */
    void GetViewportPos(int* x, int* y) const;
    
    /**
     * @brief Frame selected object (focus camera on selected GameObject)
     */
    void FrameSelected();
    
    /**
     * @brief Lock view to selected object
     */
    void SetLockViewToSelected(bool lock) { lockViewToSelected_ = lock; }
    
    /**
     * @brief Check if view is locked to selected
     */
    bool IsLockViewToSelected() const { return lockViewToSelected_; }
    
private:
    std::string title_ = "Scene";
    
    // Camera state
    Math::Vector3d cameraPosition_ = Math::Vector3d(0, 0, 10);
    Math::Vector3d cameraTarget_ = Math::Vector3d::zero;
    float cameraDistance_ = 10.0f;
    float cameraPitch_ = 0.0f;
    float cameraYaw_ = 0.0f;
    float cameraPanX_ = 0.0f;
    float cameraPanY_ = 0.0f;
    
    // Input state
    bool isRightMouseDown_ = false;
    bool isMiddleMouseDown_ = false;
    bool isLeftMouseDown_ = false;
    Math::Vector3d lastMousePos_ = Math::Vector3d::zero;
    bool isDragging_ = false;
    bool isBoxSelecting_ = false;
    Math::Vector3d boxSelectStart_ = Math::Vector3d::zero;
    Math::Vector3d boxSelectEnd_ = Math::Vector3d::zero;
    
    // Viewport
    int viewportWidth_ = 0;
    int viewportHeight_ = 0;
    int viewportX_ = 0;
    int viewportY_ = 0;
    
    // Gizmo mode
    enum class GizmoMode {
        None,
        Translate,
        Rotate,
        Scale
    };
    GizmoMode gizmoMode_ = GizmoMode::Translate;
    
    // View options
    bool showGrid_ = true;
    bool showGizmos_ = true;
    bool is2DMode_ = false;
    bool lockViewToSelected_ = false;
    
    // Fly mode (WASD flight control)
    bool flyModeEnabled_ = false;
    float flySpeed_ = 5.0f;
    
    // Overlays
    bool showOverlays_ = true;
    bool showLightingOverlay_ = true;
    bool showAudioOverlay_ = false;
    bool showNavigationOverlay_ = false;
    
    // View mode
    enum class ViewMode {
        Perspective,
        ISO,
        Orthographic
    };
    ViewMode viewMode_ = ViewMode::Perspective;
    
    // Grid settings
    float gridSize_ = 10.0f;
    float gridSubdivisions_ = 10.0f;
    
    // Gizmo display settings
    bool showGizmoIcons_ = true;
    bool showGizmoLabels_ = true;
    float gizmoSize_ = 1.0f;
    
    // Selection outline
    bool showSelectionOutline_ = true;
    float selectionOutlineWidth_ = 2.0f;
    
    /**
     * @brief Render toolbar
     */
    void RenderToolbar();
    
    /**
     * @brief Handle fly mode input (WASD flight control)
     */
    void HandleFlyModeInput();
    
    /**
     * @brief Render overlays
     */
    void RenderOverlays();
    
    /**
     * @brief Render context menu
     */
    void RenderContextMenu();
    
    /**
     * @brief Handle camera input
     */
    void HandleCameraInput();
    
    /**
     * @brief Render gizmo for selected object
     */
    void RenderGizmo(EntityID selectedId);
    
    /**
     * @brief Render grid
     */
    void RenderGrid();
    
    /**
     * @brief Handle object selection (click to select)
     */
    void HandleObjectSelection();
    
    /**
     * @brief Handle box selection (drag to select multiple objects)
     */
    void HandleBoxSelection();
    
    /**
     * @brief Calculate world ray from mouse screen position
     */
    Math::Vector3d CalculateMouseRay(const struct ImVec2& mousePos) const;
    
    /**
     * @brief Get view matrix for Scene View camera
     */
    Math::Matrix4d GetViewMatrix() const;
    
    /**
     * @brief Get projection matrix for Scene View camera
     */
    Math::Matrix4d GetProjectionMatrix() const;
    
    // Gizmo instance (fallback custom implementation)
    std::unique_ptr<class Gizmo> gizmo_;
    
    // ImGuizmo wrapper (preferred implementation)
    std::unique_ptr<class ImGuizmoWrapper> imguizmo_;
    
    // Gizmo space mode (Local/World)
    bool gizmoWorldSpace_ = false;
    
    // Camera settings
    float cameraFOV_ = 60.0f;
    float cameraNear_ = 0.1f;
    float cameraFar_ = 1000.0f;
    float cameraSpeed_ = 1.0f;  // Camera movement speed multiplier
    
    // Camera smooth interpolation
    Math::Vector3d targetCameraPosition_;
    Math::Vector3d targetCameraTarget_;
    float targetCameraDistance_;
    bool useSmoothCamera_ = false;
    
    /**
     * @brief Update camera with smooth interpolation
     */
    void UpdateCameraSmooth();
    
    /**
     * @brief Render gizmo using ImGuizmo (if available)
     */
    void RenderGizmoImGuizmo(EntityID selectedId);
    
    /**
     * @brief Render gizmo using fallback custom implementation
     */
    void RenderGizmoFallback(EntityID selectedId);
    
    /**
     * @brief Render scene settings menu
     */
    void RenderSceneSettingsMenu();
    
    /**
     * @brief Render selection outline
     */
    void RenderSelectionOutline(EntityID selectedId);
    
    /**
     * @brief Update view mode
     */
    void UpdateViewMode();
};

} // namespace UI
} // namespace Engine
