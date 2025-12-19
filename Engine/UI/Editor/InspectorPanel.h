#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <vector>
#include <unordered_map>

// Include Engine headers AFTER standard library
#include "EditorAPI.h"
#include "SelectionManager.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"

// Forward declaration for ImGui
struct ImGuiContext;

namespace Engine {
namespace UI {

// Use EntityID from EditorAPI
using EntityID = EditorAPI::EntityID;

/**
 * @brief Inspector Panel
 * 
 * Displays and edits properties of the selected GameObject (similar to Unity Inspector).
 * Shows Transform component and all other components attached to the GameObject.
 */
class InspectorPanel {
public:
    InspectorPanel();
    ~InspectorPanel() = default;
    
    /**
     * @brief Render the Inspector panel
     * Call this every frame in the ImGui render loop
     */
    void Render();
    
    /**
     * @brief Set the panel title
     */
    void SetTitle(const std::string& title) { title_ = title; }
    
    /**
     * @brief Get the panel title
     */
    const std::string& GetTitle() const { return title_; }
    
private:
    std::string title_ = "Inspector";
    
    // Currently displayed entity (cached to detect changes)
    EntityID displayedEntityId_ = 0;
    
    // Inspector lock (lock current selection)
    bool isLocked_ = false;
    EntityID lockedEntityId_ = 0;
    
    // Debug mode (show internal properties)
    bool debugMode_ = false;
    
    // Component removal tracking
    std::vector<ComponentHandle> componentsToRemove_;
    
    // Transform state for undo tracking
    struct TransformState {
        Math::Vector3d position;
        Math::Quaterniond rotation;
        Math::Vector3d scale;
    };
    ::std::unordered_map<EntityID, TransformState> lastTransformState_;
    
    /**
     * @brief Render GameObject header (name, active checkbox)
     */
    void RenderGameObjectHeader(EntityID entityId);
    
    /**
     * @brief Render Transform component
     */
    void RenderTransformComponent(EntityID entityId);
    
    /**
     * @brief Render a generic component
     */
    void RenderComponent(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId);
    
    /**
     * @brief Render Add Component button and menu
     */
    void RenderAddComponentButton(EntityID entityId);
    
    /**
     * @brief Render property editor for a double value
     */
    bool RenderDoubleProperty(const char* label, double* value, double speed = 0.1, 
                             double min = -1000.0, double max = 1000.0);
    
    /**
     * @brief Render property editor for a Vector3 (3 doubles)
     */
    bool RenderVector3Property(const char* label, double* values, 
                              double speed = 0.1, double min = -1000.0, double max = 1000.0);
    
    /**
     * @brief Render property editor for a string
     */
    bool RenderStringProperty(const char* label, std::string& value);
    
    /**
     * @brief Render property editor for a boolean
     */
    bool RenderBoolProperty(const char* label, bool& value);
    
    /**
     * @brief Render component header (with remove button, enable/disable, context menu)
     */
    bool RenderComponentHeader(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId);
    
    /**
     * @brief Render component context menu (copy, paste, reset, etc.)
     */
    void RenderComponentContextMenu(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId);
    
    /**
     * @brief Copy component data
     */
    void CopyComponent(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId);
    
    /**
     * @brief Paste component data
     */
    void PasteComponent(EntityID entityId, const std::string& componentType);
    
    /**
     * @brief Reset component to default values
     */
    void ResetComponent(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId);
    
    /**
     * @brief Reorder component (move from draggedIndex to targetIndex)
     */
    void ReorderComponent(EntityID entityId, int draggedIndex, int targetIndex);
    
    /**
     * @brief Render inspector toolbar (lock, debug mode)
     */
    void RenderInspectorToolbar();
    
    // Component clipboard (for copy/paste)
    struct ComponentClipboard {
        std::string componentType;
        std::string componentData;  // JSON serialized data
        bool isValid = false;
    };
    ComponentClipboard componentClipboard_;
    
    // Component drag state (for reordering)
    int draggedComponentIndex_ = -1;
    int targetComponentIndex_ = -1;
};

} // namespace UI
} // namespace Engine
