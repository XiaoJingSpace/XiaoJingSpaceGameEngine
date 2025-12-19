#include "HierarchyPanel.h"
#include "../../Asset/PrefabManager.h"
#include "../../Core/Prefab/PrefabConnection.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Application/Application.h"
#include "../../Core/Log.h"
#include "../../Systems/Input/Input.h"
#include <filesystem>

// ImGui includes
// Note: In a real implementation, these would be included via ImGuiIntegration
#include <imgui.h>
#include <string>
#include <algorithm>
#include <cstring>
#include <set>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

HierarchyPanel::HierarchyPanel() {
    // Initialize search filter
    memset(searchFilter_, 0, sizeof(searchFilter_));
}

void HierarchyPanel::Render() {
    // Create the window
    ImGui::Begin(title_.c_str());
    
    // Search bar
    ImGui::PushItemWidth(-1);
    if (ImGui::InputText("##Search", searchFilter_, sizeof(searchFilter_))) {
        // Filter changed, refresh view
    }
    ImGui::PopItemWidth();
    
    ImGui::Separator();
    
    // Create button
    if (ImGui::Button("+ Create")) {
        ImGui::OpenPopup("CreateMenu");
    }
    
    if (ImGui::BeginPopup("CreateMenu")) {
        RenderCreateMenu();
        ImGui::EndPopup();
    }
    
    ImGui::Separator();
    
    // Multi-select info
    RenderMultiSelectInfo();
    
    ImGui::Separator();
    
    // Render hierarchy tree
    ImGui::BeginChild("HierarchyTree");
    
    // Accept drag drop from Project Panel for prefabs
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("PREFAB_ASSET")) {
            const char* pathStr = static_cast<const char*>(payload->Data);
            std::string assetPath(pathStr);
            
            // Check if it's a prefab
            fs::path path(assetPath);
            if (path.extension() == ".prefab") {
                // Instantiate prefab in scene
                auto* scene = Application::Get().GetScene();
                auto prefab = Asset::PrefabManager::GetInstance().LoadPrefab(assetPath);
                if (prefab && scene) {
                    auto* instance = Asset::PrefabManager::GetInstance().InstantiatePrefab(prefab, scene);
                    if (instance) {
                        Core::Log::InfoFmt("Instantiated prefab: %s", assetPath.c_str());
                    }
                }
            }
        }
        ImGui::EndDragDropTarget();
    }
    
    // Get all root GameObjects
    auto rootObjects = EditorAPI::GetRootGameObjects();
    
    // Filter root objects if search is active
    if (strlen(searchFilter_) > 0) {
        for (const auto& obj : rootObjects) {
            if (MatchesFilter(obj)) {
                RenderTreeRecursive(obj.entityId, 0);
            }
        }
    } else {
        // Render all root objects
        for (const auto& obj : rootObjects) {
            RenderTreeRecursive(obj.entityId, 0);
        }
    }
    
    ImGui::EndChild();
    
    // Handle right-click on empty space
    if (ImGui::BeginPopupContextWindow("HierarchyContext")) {
        RenderCreateMenu();
        ImGui::EndPopup();
    }
    
    ImGui::End();
}

void HierarchyPanel::RenderTreeRecursive(EntityID entityId, int depth) {
    auto info = EditorAPI::GetGameObjectInfo(entityId);
    
    // Check if this node matches filter (if filter is active)
    if (strlen(searchFilter_) > 0 && !MatchesFilter(info)) {
        // Check children recursively
        auto children = EditorAPI::GetGameObjectChildren(entityId);
        for (const auto& child : children) {
            RenderTreeRecursive(child.entityId, depth);
        }
        return;
    }
    
    // Render this node
    RenderGameObjectNode(info, depth);
    
    // Render children if expanded
    bool isExpanded = expandedNodes_[entityId];
    if (isExpanded) {
        auto children = EditorAPI::GetGameObjectChildren(entityId);
        for (const auto& child : children) {
            RenderTreeRecursive(child.entityId, depth + 1);
        }
    }
}

void HierarchyPanel::RenderGameObjectNode(const EditorAPI::GameObjectInfo& info, int depth) {
    // Indentation for hierarchy depth
    for (int i = 0; i < depth; ++i) {
        ImGui::Indent();
    }
    
    // Check if node is expanded (has children)
    bool hasChildren = !info.children.empty();
    bool isExpanded = expandedNodes_[info.entityId];
    
    // Selection state
    bool isSelected = SelectionManager::GetInstance().IsSelected(info.entityId);
    
    // Prefab icon (if this is a prefab instance)
    bool isPrefabInstance = Asset::PrefabManager::GetInstance().IsPrefabInstance(
        reinterpret_cast<Core::GameObject*>(info.entityId));
    
    if (isPrefabInstance) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.2f, 1.0f)); // Yellow for prefab
        ImGui::Text("📦");
        ImGui::PopStyleColor();
        ImGui::SameLine();
    }
    
    // Icon
    const char* icon = GetGameObjectIcon(info);
    if (icon) {
        ImGui::Text("%s", icon);
        ImGui::SameLine();
    }
    
    // Expand/collapse arrow
    if (hasChildren) {
        if (ImGui::Selectable("##Expand", false, 0, ImVec2(20, 0))) {
            expandedNodes_[info.entityId] = !isExpanded;
        }
        ImGui::SameLine();
        if (isExpanded) {
            ImGui::Text("▼");
        } else {
            ImGui::Text("▶");
        }
        ImGui::SameLine();
    } else {
        // Spacing for alignment
        ImGui::Dummy(ImVec2(20, 0));
        ImGui::SameLine();
    }
    
    // GameObject name (selectable)
    ImGui::PushID(static_cast<int>(info.entityId));
    
    // Active state indicator
    if (!info.active) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
    }
    
    // Drag source for reparenting and reordering
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
        // Check if multi-selecting
        const auto& selectedObjects = SelectionManager::GetInstance().GetSelectedObjects();
        bool isMultiDrag = selectedObjects.size() > 1 && 
                          std::find(selectedObjects.begin(), selectedObjects.end(), info.entityId) != selectedObjects.end();
        
        if (isMultiDrag) {
            // Drag multiple objects
            ImGui::SetDragDropPayload("GAMEOBJECTS", selectedObjects.data(), 
                                     sizeof(EntityID) * selectedObjects.size());
            ImGui::Text("Moving %zu objects", selectedObjects.size());
        } else {
            // Drag single object
            ImGui::SetDragDropPayload("GAMEOBJECT", &info.entityId, sizeof(EntityID));
            ImGui::Text("Moving %s", info.name.c_str());
        }
        
        // Visual feedback
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::EndDragDropSource();
    }
    
    // Check for modifier keys
    bool ctrlPressed = Input::GetKey(Input::KeyCode::LeftControl) || Input::GetKey(Input::KeyCode::RightControl);
    bool shiftPressed = Input::GetKey(Input::KeyCode::LeftShift) || Input::GetKey(Input::KeyCode::RightShift);
    
    if (ImGui::Selectable(info.name.c_str(), isSelected, 
                          ImGuiSelectableFlags_AllowDoubleClick | ImGuiSelectableFlags_DontClosePopups)) {
        OnGameObjectClicked(info.entityId, ctrlPressed, shiftPressed);
        
        // Double-click to expand/collapse
        if (ImGui::IsMouseDoubleClicked(0) && hasChildren) {
            expandedNodes_[info.entityId] = !isExpanded;
        }
    }
    
    if (!info.active) {
        ImGui::PopStyleColor();
    }
    
    // Drag target for reparenting and reordering
    if (ImGui::BeginDragDropTarget()) {
        // Handle single object drag
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT")) {
            EntityID draggedId = *(EntityID*)payload->Data;
            HandleDragDrop(draggedId, info.entityId);
        }
        
        // Handle multiple objects drag
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECTS")) {
            size_t count = payload->DataSize / sizeof(EntityID);
            EntityID* draggedIds = static_cast<EntityID*>(payload->Data);
            
            for (size_t i = 0; i < count; ++i) {
                HandleDragDrop(draggedIds[i], info.entityId);
            }
        }
        
        ImGui::EndDragDropTarget();
    }
    
    // Context menu
    if (ImGui::BeginPopupContextItem()) {
        RenderContextMenu(info.entityId);
        ImGui::EndPopup();
    }
    
    ImGui::PopID();
    
    // Unindent
    for (int i = 0; i < depth; ++i) {
        ImGui::Unindent();
    }
}

void HierarchyPanel::OnGameObjectClicked(EntityID entityId, bool ctrlPressed, bool shiftPressed) {
    auto& selectionManager = SelectionManager::GetInstance();
    
    if (shiftPressed && lastClickedEntity_ != 0) {
        // Range selection (Shift+click)
        HandleRangeSelection(lastClickedEntity_, entityId);
    } else if (ctrlPressed) {
        // Toggle selection (Ctrl+click)
        if (selectionManager.IsSelected(entityId)) {
            selectionManager.RemoveFromSelection(entityId);
        } else {
            selectionManager.AddToSelection(entityId);
        }
        lastClickedEntity_ = entityId;
    } else {
        // Single selection
        selectionManager.SetSelected(entityId);
        lastClickedEntity_ = entityId;
    }
}

void HierarchyPanel::HandleRangeSelection(EntityID startEntity, EntityID endEntity) {
    auto& selectionManager = SelectionManager::GetInstance();
    
    // Get all objects in range
    std::vector<EntityID> rangeObjects = GetGameObjectsInRange(startEntity, endEntity);
    
    // Add all objects in range to selection
    for (EntityID entityId : rangeObjects) {
        selectionManager.AddToSelection(entityId);
    }
}

std::vector<EntityID> HierarchyPanel::GetGameObjectsInRange(EntityID startEntity, EntityID endEntity) {
    std::vector<EntityID> result;
    
    // Get all root objects
    auto rootObjects = EditorAPI::GetRootGameObjects();
    
    // Build flat list of all GameObjects in order
    std::vector<EntityID> allObjects;
    std::function<void(EntityID)> collectObjects = [&](EntityID entityId) {
        allObjects.push_back(entityId);
        auto children = EditorAPI::GetGameObjectChildren(entityId);
        for (const auto& child : children) {
            collectObjects(child.entityId);
        }
    };
    
    for (const auto& root : rootObjects) {
        collectObjects(root.entityId);
    }
    
    // Find start and end indices
    size_t startIndex = SIZE_MAX;
    size_t endIndex = SIZE_MAX;
    
    for (size_t i = 0; i < allObjects.size(); ++i) {
        if (allObjects[i] == startEntity) {
            startIndex = i;
        }
        if (allObjects[i] == endEntity) {
            endIndex = i;
        }
    }
    
    if (startIndex != SIZE_MAX && endIndex != SIZE_MAX) {
        size_t minIndex = std::min(startIndex, endIndex);
        size_t maxIndex = std::max(startIndex, endIndex);
        
        for (size_t i = minIndex; i <= maxIndex; ++i) {
            result.push_back(allObjects[i]);
        }
    } else {
        // Fallback: just select the end entity
        result.push_back(endEntity);
    }
    
    return result;
}

void HierarchyPanel::RenderMultiSelectInfo() {
    auto& selectionManager = SelectionManager::GetInstance();
    const auto& selectedObjects = selectionManager.GetSelectedObjects();
    
    if (selectedObjects.size() > 1) {
        ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "%zu objects selected", selectedObjects.size());
        
        // Batch operation buttons
        ImGui::SameLine();
        if (ImGui::SmallButton("Delete")) {
            HandleBatchOperation("Delete");
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Duplicate")) {
            HandleBatchOperation("Duplicate");
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Group")) {
            HandleBatchOperation("Group");
        }
    }
}

void HierarchyPanel::HandleBatchOperation(const std::string& operation) {
    auto& selectionManager = SelectionManager::GetInstance();
    const auto& selectedObjects = selectionManager.GetSelectedObjects();
    
    if (operation == "Delete") {
        for (EntityID entityId : selectedObjects) {
            EditorAPI::DestroyGameObject(entityId);
        }
        selectionManager.ClearSelection();
    } else if (operation == "Duplicate") {
        std::vector<EntityID> duplicated;
        for (EntityID entityId : selectedObjects) {
            EntityID dup = EditorAPI::DuplicateGameObject(entityId);
            if (dup != 0) {
                duplicated.push_back(dup);
            }
        }
        if (!duplicated.empty()) {
            selectionManager.SetSelectedObjects(duplicated);
        }
    } else if (operation == "Group") {
        // Create a parent GameObject and reparent all selected objects
        if (selectedObjects.size() > 1) {
            EntityID parent = EditorAPI::CreateGameObject("Group");
            for (EntityID entityId : selectedObjects) {
                EditorAPI::SetParent(entityId, parent);
            }
            selectionManager.SetSelected(parent);
            // Expand parent
            expandedNodes_[parent] = true;
        }
    }
}

void HierarchyPanel::HandleDragDrop(EntityID draggedId, EntityID targetId) {
    // Visual feedback
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    
    // Don't allow parenting to self or descendants
    bool isValidParent = true;
    if (draggedId == targetId) {
        isValidParent = false;
    } else {
        // Check if dragged object is a descendant of target
        std::function<bool(EntityID)> isDescendant = [&](EntityID parentId) -> bool {
            if (parentId == draggedId) return true;
            auto parentChildren = EditorAPI::GetGameObjectChildren(parentId);
            for (const auto& child : parentChildren) {
                if (isDescendant(child.entityId)) return true;
            }
            return false;
        };
        if (isDescendant(targetId)) {
            isValidParent = false;
        }
    }
    
    if (isValidParent) {
        // Visual highlight (green for valid drop)
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        ImVec2 min = ImGui::GetItemRectMin();
        ImVec2 max = ImGui::GetItemRectMax();
        drawList->AddRect(min, max, IM_COL32(100, 255, 100, 255), 0.0f, 0, 2.0f);
        
        if (ImGui::IsMouseReleased(0)) {
            EditorAPI::SetParent(draggedId, targetId);
            // Expand parent to show new child
            expandedNodes_[targetId] = true;
            Core::Log::InfoFmt("Reparented GameObject");
        }
    } else {
        // Invalid drop - show red highlight
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        ImVec2 min = ImGui::GetItemRectMin();
        ImVec2 max = ImGui::GetItemRectMax();
        drawList->AddRect(min, max, IM_COL32(255, 0, 0, 255), 0.0f, 0, 2.0f);
    }
}

void HierarchyPanel::RenderContextMenu(EntityID entityId) {
    auto& selectionManager = SelectionManager::GetInstance();
    const auto& selectedObjects = selectionManager.GetSelectedObjects();
    bool isMultiSelect = selectedObjects.size() > 1;
    
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    bool isPrefabInstance = Asset::PrefabManager::GetInstance().IsPrefabInstance(gameObject);
    auto info = EditorAPI::GetGameObjectInfo(entityId);
    
    if (ImGui::MenuItem("Create Child")) {
        auto newObj = EditorAPI::CreateGameObject("GameObject");
        EditorAPI::SetParent(newObj, entityId);
        selectionManager.SetSelected(newObj);
    }
    
    if (ImGui::MenuItem("Duplicate")) {
        if (isMultiSelect) {
            HandleBatchOperation("Duplicate");
        } else {
            auto duplicated = EditorAPI::DuplicateGameObject(entityId);
            selectionManager.SetSelected(duplicated);
        }
    }
    
    ImGui::Separator();
    
    // Multi-select operations
    if (isMultiSelect) {
        if (ImGui::MenuItem("Group")) {
            HandleBatchOperation("Group");
        }
        if (ImGui::MenuItem("Ungroup")) {
            // TODO: Implement ungroup
        }
        ImGui::Separator();
    }
    
    // Prefab-specific menu items (only for single selection)
    if (!isMultiSelect && isPrefabInstance) {
        if (ImGui::MenuItem("Open Prefab")) {
            // TODO: Open prefab asset in inspector
        }
        if (ImGui::MenuItem("Unpack Prefab")) {
            // Break prefab connection
            Asset::PrefabManager::GetInstance().UnregisterInstance(gameObject);
            Core::Log::InfoFmt("Unpacked prefab: %s", info.name.c_str());
        }
        if (ImGui::MenuItem("Select Prefab Asset")) {
            // TODO: Select prefab asset in Project panel
        }
        ImGui::Separator();
    }
    
    if (ImGui::MenuItem("Delete")) {
        if (isMultiSelect) {
            HandleBatchOperation("Delete");
        } else {
            EditorAPI::DestroyGameObject(entityId);
            selectionManager.ClearSelection();
        }
    }
    
    ImGui::Separator();
    
    auto info = EditorAPI::GetGameObjectInfo(entityId);
    if (ImGui::MenuItem(info.active ? "Deactivate" : "Activate")) {
        EditorAPI::SetGameObjectActive(entityId, !info.active);
    }
}

void HierarchyPanel::RenderCreateMenu() {
    if (ImGui::MenuItem("Create Empty")) {
        auto newObj = EditorAPI::CreateGameObject("GameObject");
        SelectionManager::GetInstance().SetSelected(newObj);
    }
    
    if (ImGui::BeginMenu("3D Object")) {
        if (ImGui::MenuItem("Cube")) {
            auto newObj = EditorAPI::CreateGameObject("Cube");
            // TODO: Add MeshRenderer component
            SelectionManager::GetInstance().SetSelected(newObj);
        }
        if (ImGui::MenuItem("Sphere")) {
            auto newObj = EditorAPI::CreateGameObject("Sphere");
            // TODO: Add MeshRenderer component
            SelectionManager::GetInstance().SetSelected(newObj);
        }
        if (ImGui::MenuItem("Plane")) {
            auto newObj = EditorAPI::CreateGameObject("Plane");
            // TODO: Add MeshRenderer component
            SelectionManager::GetInstance().SetSelected(newObj);
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::BeginMenu("Light")) {
        if (ImGui::MenuItem("Directional Light")) {
            auto newObj = EditorAPI::CreateGameObject("Directional Light");
            // TODO: Add Light component
            SelectionManager::GetInstance().SetSelected(newObj);
        }
        if (ImGui::MenuItem("Point Light")) {
            auto newObj = EditorAPI::CreateGameObject("Point Light");
            // TODO: Add Light component
            SelectionManager::GetInstance().SetSelected(newObj);
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::MenuItem("Camera")) {
        auto newObj = EditorAPI::CreateGameObject("Camera");
        // TODO: Add Camera component
        SelectionManager::GetInstance().SetSelected(newObj);
    }
}

bool HierarchyPanel::MatchesFilter(const EditorAPI::GameObjectInfo& info) const {
    if (strlen(searchFilter_) == 0) {
        return true;
    }
    
    // Simple case-insensitive substring match
    std::string nameLower = info.name;
    std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
    
    std::string filterLower = searchFilter_;
    std::transform(filterLower.begin(), filterLower.end(), filterLower.begin(), ::tolower);
    
    return nameLower.find(filterLower) != std::string::npos;
}

const char* HierarchyPanel::GetGameObjectIcon(const EditorAPI::GameObjectInfo& info) const {
    // Get components to determine icon
    auto components = EditorAPI::GetGameObjectComponents(info.entityId);
    
    for (const auto& comp : components) {
        if (comp.typeName == "Camera") {
            return "📷";
        } else if (comp.typeName == "Light") {
            return "💡";
        }
    }
    
    return nullptr; // Default: no icon
}

} // namespace UI
} // namespace Engine
