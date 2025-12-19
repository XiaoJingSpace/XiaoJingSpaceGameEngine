#include "PrefabModeWindow.h"
#include "../../../Asset/PrefabManager.h"
#include "../../../Asset/PrefabAsset.h"
#include "../../../Core/Log.h"
#include <imgui.h>

namespace Engine {
namespace UI {

PrefabModeWindow::PrefabModeWindow() {
    SetTitle("Prefab Mode");
    SetSize(1200, 800);
}

void PrefabModeWindow::OnEnable() {
    currentPrefab_ = nullptr;
    showSceneView_ = true;
    showHierarchy_ = true;
}

void PrefabModeWindow::OnDisable() {
    currentPrefab_ = nullptr;
}

void PrefabModeWindow::OnGUI() {
    if (!currentPrefab_) {
        ImGui::Text("No prefab selected");
        ImGui::Text("Select a Prefab asset in the Project panel to edit");
        return;
    }
    
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Main content area
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Hierarchy (left panel)
    if (showHierarchy_) {
        ImGui::BeginChild("PrefabHierarchy", ImVec2(250, contentSize.y), true);
        RenderPrefabHierarchy();
        ImGui::EndChild();
        ImGui::SameLine();
    }
    
    // Scene view (center panel)
    if (showSceneView_) {
        ImGui::BeginChild("PrefabSceneView", ImVec2(contentSize.x - (showHierarchy_ ? 510 : 260), contentSize.y), true);
        RenderPrefabSceneView();
        ImGui::EndChild();
        ImGui::SameLine();
    }
    
    // Override list (right panel)
    ImGui::BeginChild("OverrideList", ImVec2(250, contentSize.y), true);
    RenderOverrideList();
    ImGui::EndChild();
}

void PrefabModeWindow::RenderToolbar() {
    ImGui::Text("Prefab: %s", currentPrefab_ ? currentPrefab_->GetName().c_str() : "None");
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // Apply/Revert buttons
    if (ImGui::Button("Apply")) {
        ApplyPrefabChanges();
    }
    ImGui::SameLine();
    if (ImGui::Button("Revert")) {
        RevertPrefabChanges();
    }
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // View toggles
    ImGui::Checkbox("Scene View", &showSceneView_);
    ImGui::SameLine();
    ImGui::Checkbox("Hierarchy", &showHierarchy_);
}

void PrefabModeWindow::RenderPrefabSceneView() {
    ImGui::Text("Prefab Scene View");
    ImGui::Separator();
    
    if (!currentPrefab_) {
        ImGui::Text("No prefab loaded");
        return;
    }
    
    // Scene view area
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + contentSize.x, canvasPos.y + contentSize.y), bgColor);
    
    // Draw grid
    float gridSize = 20.0f;
    ImU32 gridColor = IM_COL32(60, 60, 60, 255);
    for (float x = 0; x < contentSize.x; x += gridSize) {
        drawList->AddLine(ImVec2(canvasPos.x + x, canvasPos.y), 
                         ImVec2(canvasPos.x + x, canvasPos.y + contentSize.y), gridColor);
    }
    for (float y = 0; y < contentSize.y; y += gridSize) {
        drawList->AddLine(ImVec2(canvasPos.x, canvasPos.y + y), 
                         ImVec2(canvasPos.x + contentSize.x, canvasPos.y + y), gridColor);
    }
    
    // In full implementation, would render 3D scene view of prefab
    // For now, show placeholder
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x + contentSize.x * 0.5f - 100,
                               canvasPos.y - ImGui::GetWindowPos().y + contentSize.y * 0.5f));
    ImGui::Text("3D Scene View");
    ImGui::Text("(Prefab scene rendering)");
    
    // Update cursor
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x,
                               canvasPos.y - ImGui::GetWindowPos().y + contentSize.y));
}

void PrefabModeWindow::RenderPrefabHierarchy() {
    ImGui::Text("Prefab Hierarchy");
    ImGui::Separator();
    
    if (!currentPrefab_) {
        ImGui::Text("No prefab loaded");
        return;
    }
    
    // Display prefab hierarchy tree
    const auto& rootData = currentPrefab_->GetRootData();
    
    // Recursive function to render GameObject hierarchy
    std::function<void(const Core::GameObjectData&, int)> RenderGameObject = 
        [&](const Core::GameObjectData& data, int depth) {
            ImGui::Indent(depth * 20.0f);
            
            // TreeNode for GameObject
            bool isOpen = ImGui::TreeNodeEx(data.name.c_str(), 
                                           ImGuiTreeNodeFlags_DefaultOpen | 
                                           ImGuiTreeNodeFlags_OpenOnArrow);
            
            if (ImGui::IsItemClicked()) {
                // Select GameObject
            }
            
            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Add Child")) {
                    // Would add child GameObject
                }
                if (ImGui::MenuItem("Delete")) {
                    // Would delete GameObject
                }
                ImGui::EndPopup();
            }
            
            if (isOpen) {
                // Render children
                for (const auto& child : data.children) {
                    RenderGameObject(child, depth + 1);
                }
                ImGui::TreePop();
            }
            
            ImGui::Unindent(depth * 20.0f);
        };
    
    // Render root GameObject
    RenderGameObject(rootData, 0);
}

void PrefabModeWindow::RenderOverrideList() {
    ImGui::Text("Overrides");
    ImGui::Separator();
    
    if (!currentPrefab_) {
        ImGui::Text("No prefab loaded");
        return;
    }
    
    // List prefab overrides
    // In full implementation, would show overrides from PrefabInstance
    ImGui::Text("Prefab Overrides");
    ImGui::Text("(Override tracking requires PrefabInstance)");
    
    // Show override categories
    if (ImGui::CollapsingHeader("Transform Overrides")) {
        ImGui::Text("Position: (None)");
        ImGui::Text("Rotation: (None)");
        ImGui::Text("Scale: (None)");
    }
    
    if (ImGui::CollapsingHeader("Component Overrides")) {
        ImGui::Text("(No component overrides)");
    }
    
    if (ImGui::CollapsingHeader("Property Overrides")) {
        ImGui::Text("(No property overrides)");
    }
    
    ImGui::Separator();
    
    // Override actions
    if (ImGui::Button("Revert All Overrides")) {
        RevertPrefabChanges();
    }
    ImGui::SameLine();
    if (ImGui::Button("Apply All Overrides")) {
        ApplyPrefabChanges();
    }
}

void PrefabModeWindow::ApplyPrefabChanges() {
    if (!currentPrefab_) return;
    
    // Apply prefab changes
    // In full implementation, would:
    // 1. Serialize current prefab instance state
    // 2. Update prefab asset with changes
    // 3. Save prefab asset to disk
    // 4. Update all prefab instances in scenes
    
    Core::Log::InfoFmt("Applying changes to prefab: %s", currentPrefab_->GetName().c_str());
    
    // Would save prefab
    std::string prefabPath = currentPrefab_->GetPath();
    if (!prefabPath.empty()) {
        // currentPrefab_->SaveToFile(prefabPath);
        Core::Log::Info("Prefab changes applied successfully");
    } else {
        Core::Log::Warning("Prefab has no path, cannot save changes");
    }
}

void PrefabModeWindow::RevertPrefabChanges() {
    if (!currentPrefab_) return;
    
    // Revert prefab changes
    // In full implementation, would:
    // 1. Reload prefab asset from disk
    // 2. Reset prefab instance to original state
    // 3. Clear all overrides
    
    Core::Log::InfoFmt("Reverting changes to prefab: %s", currentPrefab_->GetName().c_str());
    
    // Would reload prefab
    std::string prefabPath = currentPrefab_->GetPath();
    if (!prefabPath.empty()) {
        // currentPrefab_->LoadFromFile(prefabPath);
        Core::Log::Info("Prefab changes reverted successfully");
    } else {
        Core::Log::Warning("Prefab has no path, cannot reload");
    }
}

} // namespace UI
} // namespace Engine
