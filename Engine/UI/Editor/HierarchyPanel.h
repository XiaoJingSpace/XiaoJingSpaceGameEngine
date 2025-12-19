#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <vector>
#include <unordered_map>

// Include Engine headers AFTER standard library
#include "EditorAPI.h"
#include "SelectionManager.h"

// Forward declaration for ImGui
struct ImGuiContext;

namespace Engine {
namespace UI {

// Use EntityID from EditorAPI (it's a type alias inside EditorAPI class)
using EntityID = EditorAPI::EntityID;

/**
 * @brief Hierarchy Panel
 * 
 * Displays the scene hierarchy tree (similar to Unity Hierarchy panel).
 * Shows all GameObjects in a tree structure with parent-child relationships.
 */
class HierarchyPanel {
public:
    HierarchyPanel();
    ~HierarchyPanel() = default;
    
    /**
     * @brief Render the Hierarchy panel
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
    std::string title_ = "Hierarchy";
    
    // Search filter
    char searchFilter_[256] = {0};
    
    // Expanded nodes (track which nodes are expanded in the tree)
    ::std::unordered_map<EntityID, bool> expandedNodes_;
    
    // Multi-select state
    EntityID lastClickedEntity_ = 0;
    bool isMultiSelecting_ = false;
    
    /**
     * @brief Render a single GameObject node in the tree
     */
    void RenderGameObjectNode(const EditorAPI::GameObjectInfo& info, int depth = 0);
    
    /**
     * @brief Render the tree recursively
     */
    void RenderTreeRecursive(EntityID entityId, int depth = 0);
    
    /**
     * @brief Check if a GameObject matches the search filter
     */
    bool MatchesFilter(const EditorAPI::GameObjectInfo& info) const;
    
    /**
     * @brief Handle GameObject node click (with multi-select support)
     */
    void OnGameObjectClicked(EntityID entityId, bool ctrlPressed, bool shiftPressed);
    
    /**
     * @brief Handle range selection (Shift+click)
     */
    void HandleRangeSelection(EntityID startEntity, EntityID endEntity);
    
    /**
     * @brief Get all GameObjects in range (for Shift+click selection)
     */
    std::vector<EntityID> GetGameObjectsInRange(EntityID startEntity, EntityID endEntity);
    
    /**
     * @brief Render context menu for GameObject(s)
     */
    void RenderContextMenu(EntityID entityId);
    
    /**
     * @brief Render create menu
     */
    void RenderCreateMenu();
    
    /**
     * @brief Get icon/prefix for GameObject (based on type/components)
     */
    const char* GetGameObjectIcon(const EditorAPI::GameObjectInfo& info) const;
    
    /**
     * @brief Render multi-select info
     */
    void RenderMultiSelectInfo();
    
    /**
     * @brief Handle batch operations for multi-selected objects
     */
    void HandleBatchOperation(const std::string& operation);
    
    /**
     * @brief Handle drag and drop operation
     */
    void HandleDragDrop(EntityID draggedId, EntityID targetId);
};

} // namespace UI
} // namespace Engine
