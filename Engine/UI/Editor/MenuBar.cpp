#include "MenuBar.h"
#include "EditorWindow.h"
#include "EditorWindowManager.h"
#include "ShortcutManager.h"
#include "UndoSystem.h"
#include "ClipboardManager.h"
#include "SelectionManager.h"
#include "LayoutManager.h"
#include "MenuItemRegistry.h"
#include "../../Systems/Input/Input.h"
#include "../../Application/Application.h"
#include "../../Core/Scene/Scene.h"
#include "../../Core/Scene/SceneSerializer.h"
#include "../../Core/Log.h"
#include "../../UI/Editor/EditorAPI.h"
#include <imgui.h>
#include <filesystem>
#include <sstream>
#include <map>

namespace Engine {
namespace UI {

MenuBar::MenuBar() {
}

void MenuBar::Render() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            RenderFileMenu();
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Edit")) {
            RenderEditMenu();
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("GameObject")) {
            RenderGameObjectMenu();
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Component")) {
            RenderComponentMenu();
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Window")) {
            RenderWindowMenu();
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Help")) {
            RenderHelpMenu();
            ImGui::EndMenu();
        }
        
        ImGui::EndMainMenuBar();
    }
}

void MenuBar::RenderFileMenu() {
    if (ImGui::MenuItem("New Scene", "Ctrl+N")) {
        // Create new scene
        auto newScene = std::make_unique<Core::Scene>("New Scene");
        Application::Get().SetScene(std::move(newScene));
        
        // Update editor UI
        auto* editorUI = Application::Get().GetEditorUI();
        if (editorUI) {
            editorUI->SetCurrentScene(Application::Get().GetScene());
        }
        
        currentScenePath_.clear();
        Core::Log::Info("New scene created");
    }
    
    if (ImGui::MenuItem("Open Scene", "Ctrl+O")) {
        ShowOpenSceneDialog();
    }
    
    bool canSave = !currentScenePath_.empty();
    if (ImGui::MenuItem("Save Scene", "Ctrl+S", false, canSave)) {
        // Save to current path
        auto* scene = Application::Get().GetScene();
        if (scene && !currentScenePath_.empty()) {
            if (Core::SceneSerializer::SaveScene(scene, currentScenePath_)) {
                Core::Log::InfoFmt("Scene saved: %s", currentScenePath_.c_str());
            } else {
                Core::Log::ErrorFmt("Failed to save scene: %s", currentScenePath_.c_str());
            }
        }
    }
    
    if (ImGui::MenuItem("Save Scene As...", "Ctrl+Shift+S")) {
        ShowSaveSceneDialog();
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Build Settings...", "Ctrl+Shift+B")) {
        auto& windowManager = EditorWindowManager::GetInstance();
        windowManager.OpenWindow("Window/Build Settings");
    }
    
    if (ImGui::MenuItem("Build and Run", "Ctrl+B")) {
        // TODO: Build and run
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Exit")) {
        // TODO: Exit application
    }
}

void MenuBar::ShowOpenSceneDialog() {
    // Simple file path input dialog
    // In a full implementation, use ImGuiFileDialog or native file dialog
    static char filePath[512] = "Assets/Scenes/";
    static bool showDialog = false;
    
    if (!showDialog) {
        showDialog = true;
        strncpy(filePath, "Assets/Scenes/", sizeof(filePath) - 1);
    }
    
    if (showDialog) {
        ImGui::OpenPopup("Open Scene");
    }
    
    if (ImGui::BeginPopupModal("Open Scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Enter scene file path:");
        ImGui::InputText("##Path", filePath, sizeof(filePath));
        
        if (ImGui::Button("Open", ImVec2(120, 0))) {
            std::string path(filePath);
            if (!path.empty()) {
                auto* loadedScene = Core::SceneSerializer::LoadScene(path);
                if (loadedScene) {
                    Application::Get().SetScene(std::unique_ptr<Core::Scene>(loadedScene));
                    
                    // Update editor UI
                    auto* editorUI = Application::Get().GetEditorUI();
                    if (editorUI) {
                        editorUI->SetCurrentScene(Application::Get().GetScene());
                    }
                    
                    currentScenePath_ = path;
                    Core::Log::InfoFmt("Scene loaded: %s", path.c_str());
                } else {
                    Core::Log::ErrorFmt("Failed to load scene: %s", path.c_str());
                }
            }
            showDialog = false;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            showDialog = false;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
}

void MenuBar::ShowSaveSceneDialog() {
    // Simple file path input dialog
    static char filePath[512] = "Assets/Scenes/NewScene.scene";
    static bool showDialog = false;
    
    if (!showDialog) {
        showDialog = true;
        if (currentScenePath_.empty()) {
            strncpy(filePath, "Assets/Scenes/NewScene.scene", sizeof(filePath) - 1);
        } else {
            strncpy(filePath, currentScenePath_.c_str(), sizeof(filePath) - 1);
        }
    }
    
    if (showDialog) {
        ImGui::OpenPopup("Save Scene As");
    }
    
    if (ImGui::BeginPopupModal("Save Scene As", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Enter scene file path:");
        ImGui::InputText("##Path", filePath, sizeof(filePath));
        
        if (ImGui::Button("Save", ImVec2(120, 0))) {
            std::string path(filePath);
            if (!path.empty()) {
                auto* scene = Application::Get().GetScene();
                if (scene) {
                    // Ensure .scene extension
                    if (path.find('.') == std::string::npos) {
                        path += ".scene";
                    }
                    
                    if (Core::SceneSerializer::SaveScene(scene, path)) {
                        currentScenePath_ = path;
                        Core::Log::InfoFmt("Scene saved: %s", path.c_str());
                    } else {
                        Core::Log::ErrorFmt("Failed to save scene: %s", path.c_str());
                    }
                }
            }
            showDialog = false;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            showDialog = false;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
}

void MenuBar::RenderEditMenu() {
    auto& undoSystem = UndoSystem::GetInstance();
    auto& shortcutManager = ShortcutManager::GetInstance();
    
    if (ImGui::MenuItem("Undo", "Ctrl+Z", false, undoSystem.CanUndo())) {
        undoSystem.Undo();
    }
    
    if (ImGui::MenuItem("Redo", "Ctrl+Y", false, undoSystem.CanRedo())) {
        undoSystem.Redo();
    }
    
    ImGui::Separator();
    
    EntityID selectedId = SelectionManager::GetInstance().GetSelected();
    bool hasSelection = selectedId != 0;
    auto& clipboard = ClipboardManager::GetInstance();
    
    if (ImGui::MenuItem("Cut", "Ctrl+X", false, hasSelection)) {
        clipboard.Cut(selectedId);
    }
    
    if (ImGui::MenuItem("Copy", "Ctrl+C", false, hasSelection)) {
        clipboard.Copy(selectedId);
    }
    
    if (ImGui::MenuItem("Paste", "Ctrl+V", false, clipboard.HasData())) {
        EntityID pastedId = clipboard.Paste();
        if (pastedId != 0 && clipboard.IsCutMode()) {
            // Delete original GameObject after paste in cut mode
            EditorAPI::DestroyGameObject(clipboard.GetCutEntityId());
            clipboard.Clear();
        }
    }
    
    if (ImGui::MenuItem("Duplicate", "Ctrl+D", false, hasSelection)) {
        // Duplicate is like Copy + Paste
        clipboard.Copy(selectedId);
        EntityID duplicatedId = clipboard.Paste();
        if (duplicatedId != 0) {
            clipboard.Clear(); // Clear clipboard after duplicate
        }
    }
    
    if (ImGui::MenuItem("Delete", "Del", false, hasSelection)) {
        EditorAPI::DestroyGameObject(selectedId);
        SelectionManager::GetInstance().ClearSelection();
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Frame Selected", "F", false, hasSelection)) {
        auto* editorUI = Application::Get().GetEditorUI();
        if (editorUI) {
            editorUI->GetSceneViewPanel().FrameSelected();
        }
    }
    
    auto* editorUI = Application::Get().GetEditorUI();
    bool isLocked = editorUI ? editorUI->GetSceneViewPanel().IsLockViewToSelected() : false;
    if (ImGui::MenuItem("Lock View to Selected", nullptr, isLocked, hasSelection)) {
        if (editorUI) {
            editorUI->GetSceneViewPanel().SetLockViewToSelected(!isLocked);
        }
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Project Settings...")) {
        auto& windowManager = EditorWindowManager::GetInstance();
        windowManager.OpenWindow("Window/Project Settings");
    }
    
    if (ImGui::MenuItem("Preferences...")) {
        // Open Preferences window (Editor preferences, not project settings)
        auto& windowManager = EditorWindowManager::GetInstance();
        windowManager.OpenWindow("Window/Preferences");
    }
}

void MenuBar::RenderGameObjectMenu() {
    if (ImGui::MenuItem("Create Empty")) {
        EntityID newObj = EditorAPI::CreateGameObject("GameObject");
        if (newObj != 0) {
            SelectionManager::GetInstance().SetSelected(newObj);
            Core::Log::Info("Created empty GameObject");
        }
    }
    
    if (ImGui::BeginMenu("3D Object")) {
        if (ImGui::MenuItem("Cube")) {
            EntityID newObj = EditorAPI::CreateGameObject("Cube");
            if (newObj != 0) {
                // Add MeshRenderer component (if component system supports it)
                EditorAPI::AddComponent(newObj, "MeshRenderer");
                SelectionManager::GetInstance().SetSelected(newObj);
                Core::Log::Info("Created Cube");
            }
        }
        if (ImGui::MenuItem("Sphere")) {
            EntityID newObj = EditorAPI::CreateGameObject("Sphere");
            if (newObj != 0) {
                EditorAPI::AddComponent(newObj, "MeshRenderer");
                SelectionManager::GetInstance().SetSelected(newObj);
                Core::Log::Info("Created Sphere");
            }
        }
        if (ImGui::MenuItem("Capsule")) {
            EntityID newObj = EditorAPI::CreateGameObject("Capsule");
            if (newObj != 0) {
                EditorAPI::AddComponent(newObj, "MeshRenderer");
                SelectionManager::GetInstance().SetSelected(newObj);
                Core::Log::Info("Created Capsule");
            }
        }
        if (ImGui::MenuItem("Cylinder")) {
            EntityID newObj = EditorAPI::CreateGameObject("Cylinder");
            if (newObj != 0) {
                EditorAPI::AddComponent(newObj, "MeshRenderer");
                SelectionManager::GetInstance().SetSelected(newObj);
                Core::Log::Info("Created Cylinder");
            }
        }
        if (ImGui::MenuItem("Plane")) {
            EntityID newObj = EditorAPI::CreateGameObject("Plane");
            if (newObj != 0) {
                EditorAPI::AddComponent(newObj, "MeshRenderer");
                SelectionManager::GetInstance().SetSelected(newObj);
                Core::Log::Info("Created Plane");
            }
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::BeginMenu("Light")) {
        if (ImGui::MenuItem("Directional Light")) {
            EntityID newObj = EditorAPI::CreateGameObject("Directional Light");
            if (newObj != 0) {
                EditorAPI::AddComponent(newObj, "Light");
                SelectionManager::GetInstance().SetSelected(newObj);
                Core::Log::Info("Created Directional Light");
            }
        }
        if (ImGui::MenuItem("Point Light")) {
            EntityID newObj = EditorAPI::CreateGameObject("Point Light");
            if (newObj != 0) {
                EditorAPI::AddComponent(newObj, "Light");
                SelectionManager::GetInstance().SetSelected(newObj);
                Core::Log::Info("Created Point Light");
            }
        }
        if (ImGui::MenuItem("Spot Light")) {
            EntityID newObj = EditorAPI::CreateGameObject("Spot Light");
            if (newObj != 0) {
                EditorAPI::AddComponent(newObj, "Light");
                SelectionManager::GetInstance().SetSelected(newObj);
                Core::Log::Info("Created Spot Light");
            }
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::MenuItem("Camera")) {
        EntityID newObj = EditorAPI::CreateGameObject("Camera");
        if (newObj != 0) {
            EditorAPI::AddComponent(newObj, "Camera");
            SelectionManager::GetInstance().SetSelected(newObj);
            Core::Log::Info("Created Camera");
        }
    }
    
    ImGui::Separator();
    
    EntityID selectedId = SelectionManager::GetInstance().GetSelected();
    bool hasSelection = selectedId != 0;
    
    if (ImGui::MenuItem("Center On Children", nullptr, false, hasSelection)) {
        EditorAPI::CenterOnChildren(selectedId);
    }
    
    if (ImGui::MenuItem("Make Parent", nullptr, false, hasSelection)) {
        // Show dialog to select child object
        static bool showMakeParentDialog = false;
        static EntityID parentId = 0;
        
        if (!showMakeParentDialog) {
            showMakeParentDialog = true;
            parentId = selectedId;
        }
        
        if (showMakeParentDialog) {
            ImGui::OpenPopup("Make Parent");
        }
        
        if (ImGui::BeginPopupModal("Make Parent", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Select GameObject to make child of:");
            ImGui::Text("%s", EditorAPI::GetGameObjectInfo(parentId).name.c_str());
            ImGui::Separator();
            
            // List all GameObjects
            auto rootObjects = EditorAPI::GetRootGameObjects();
            ImGui::BeginChild("GameObjectList", ImVec2(300, 200), true);
            
            std::function<void(EntityID, int)> renderObject = [&](EntityID id, int depth) {
                auto info = EditorAPI::GetGameObjectInfo(id);
                
                // Skip if this is the parent itself
                if (id == parentId) {
                    return;
                }
                
                for (int i = 0; i < depth; ++i) {
                    ImGui::Indent();
                }
                
                if (ImGui::Selectable(info.name.c_str(), false)) {
                    EditorAPI::SetParent(id, parentId);
                    showMakeParentDialog = false;
                    ImGui::CloseCurrentPopup();
                }
                
                for (int i = 0; i < depth; ++i) {
                    ImGui::Unindent();
                }
                
                // Render children
                auto children = EditorAPI::GetGameObjectChildren(id);
                for (const auto& child : children) {
                    renderObject(child.entityId, depth + 1);
                }
            };
            
            for (const auto& obj : rootObjects) {
                renderObject(obj.entityId, 0);
            }
            
            ImGui::EndChild();
            
            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                showMakeParentDialog = false;
                ImGui::CloseCurrentPopup();
            }
            
            // Close dialog if clicked outside
            if (ImGui::IsMouseClicked(0) && !ImGui::IsWindowHovered()) {
                showMakeParentDialog = false;
                ImGui::CloseCurrentPopup();
            }
            
            ImGui::EndPopup();
        } else {
            // Reset dialog state if popup was closed
            showMakeParentDialog = false;
        }
    }
    
    if (ImGui::MenuItem("Clear Parent", nullptr, false, hasSelection)) {
        EditorAPI::RemoveParent(selectedId);
        Core::Log::Info("Cleared parent");
    }
}

void MenuBar::RenderComponentMenu() {
    EntityID selectedId = SelectionManager::GetInstance().GetSelected();
    bool hasSelection = selectedId != 0;
    
    if (!hasSelection) {
        ImGui::TextDisabled("No GameObject selected");
        return;
    }
    
    if (ImGui::BeginMenu("Mesh")) {
        if (ImGui::MenuItem("Mesh Filter")) {
            EditorAPI::AddComponent(selectedId, "MeshFilter");
        }
        if (ImGui::MenuItem("Mesh Renderer")) {
            EditorAPI::AddComponent(selectedId, "MeshRenderer");
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::BeginMenu("Effects")) {
        if (ImGui::MenuItem("Particle System")) {
            EditorAPI::AddComponent(selectedId, "ParticleSystem");
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::BeginMenu("Physics")) {
        if (ImGui::MenuItem("Rigidbody")) {
            EditorAPI::AddComponent(selectedId, "Rigidbody");
        }
        if (ImGui::MenuItem("Box Collider")) {
            EditorAPI::AddComponent(selectedId, "BoxCollider");
        }
        if (ImGui::MenuItem("Sphere Collider")) {
            EditorAPI::AddComponent(selectedId, "SphereCollider");
        }
        if (ImGui::MenuItem("Capsule Collider")) {
            EditorAPI::AddComponent(selectedId, "CapsuleCollider");
        }
        if (ImGui::MenuItem("Mesh Collider")) {
            EditorAPI::AddComponent(selectedId, "MeshCollider");
        }
        ImGui::EndMenu();
    }
    
    if (ImGui::BeginMenu("Rendering")) {
        if (ImGui::MenuItem("Camera")) {
            EditorAPI::AddComponent(selectedId, "Camera");
        }
        if (ImGui::MenuItem("Light")) {
            EditorAPI::AddComponent(selectedId, "Light");
        }
        ImGui::EndMenu();
    }
}

void MenuBar::RenderWindowMenu() {
    auto* editorUI = Application::Get().GetEditorUI();
    if (!editorUI) {
        return;
    }
    
    // Standard windows with visibility toggle
    bool sceneVisible = editorUI->IsPanelVisible("Scene");
    if (ImGui::MenuItem("Scene", nullptr, sceneVisible)) {
        editorUI->SetPanelVisible("Scene", !sceneVisible);
    }
    
    bool gameVisible = editorUI->IsPanelVisible("Game");
    if (ImGui::MenuItem("Game", nullptr, gameVisible)) {
        editorUI->SetPanelVisible("Game", !gameVisible);
    }
    
    bool inspectorVisible = editorUI->IsPanelVisible("Inspector");
    if (ImGui::MenuItem("Inspector", nullptr, inspectorVisible)) {
        editorUI->SetPanelVisible("Inspector", !inspectorVisible);
    }
    
    bool hierarchyVisible = editorUI->IsPanelVisible("Hierarchy");
    if (ImGui::MenuItem("Hierarchy", nullptr, hierarchyVisible)) {
        editorUI->SetPanelVisible("Hierarchy", !hierarchyVisible);
    }
    
    bool projectVisible = editorUI->IsPanelVisible("Project");
    if (ImGui::MenuItem("Project", nullptr, projectVisible)) {
        editorUI->SetPanelVisible("Project", !projectVisible);
    }
    
    bool consoleVisible = editorUI->IsPanelVisible("Console");
    if (ImGui::MenuItem("Console", nullptr, consoleVisible)) {
        editorUI->SetPanelVisible("Console", !consoleVisible);
    }
    
    ImGui::Separator();
    
    // Dynamic windows from EditorWindowManager
    for (const auto& path : registeredPaths) {
        // Parse menu path (e.g., "Window/About" -> "About")
        size_t lastSlash = path.find_last_of('/');
        std::string menuItemName = (lastSlash != std::string::npos) 
            ? path.substr(lastSlash + 1) 
            : path;
        
        bool isOpen = windowManager.IsWindowOpen(path);
        
        if (ImGui::MenuItem(menuItemName.c_str(), nullptr, isOpen)) {
            windowManager.OpenWindow(path);
        }
    }
    
    ImGui::Separator();
    
    // Render menu items from MenuItemRegistry
    auto registeredItems = MenuItemRegistry::GetRegisteredMenuItems();
    if (!registeredItems.empty()) {
        // Group items by menu
        std::map<std::string, std::vector<std::string>> menuGroups;
        
        for (const auto& menuPath : registeredItems) {
            std::vector<std::string> parts;
            std::istringstream iss(menuPath);
            std::string part;
            while (std::getline(iss, part, '/')) {
                parts.push_back(part);
            }
            
            if (parts.size() > 1) {
                std::string menuName = parts[0];
                menuGroups[menuName].push_back(menuPath);
            }
        }
        
        // Render grouped items
        for (const auto& group : menuGroups) {
            if (ImGui::BeginMenu(group.first.c_str())) {
                for (const auto& menuPath : group.second) {
                    size_t lastSlash = menuPath.find_last_of('/');
                    std::string itemName = (lastSlash != std::string::npos) 
                        ? menuPath.substr(lastSlash + 1) 
                        : menuPath;
                    
                    std::string shortcut = MenuItemRegistry::GetMenuItemShortcut(menuPath);
                    bool enabled = MenuItemRegistry::IsMenuItemEnabled(menuPath);
                    
                    std::string displayName = itemName;
                    if (!shortcut.empty()) {
                        displayName += "\t" + shortcut;
                    }
                    
                    if (ImGui::MenuItem(displayName.c_str(), nullptr, false, enabled)) {
                        MenuItemRegistry::ExecuteMenuItem(menuPath);
                    }
                }
                ImGui::EndMenu();
            }
        }
    }
    
}

void MenuBar::RenderHelpMenu() {
    auto& windowManager = EditorWindowManager::GetInstance();
    
    if (ImGui::MenuItem("About")) {
        windowManager.OpenWindow("Window/About");
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Documentation")) {
        // Open documentation in browser
        #ifdef _WIN32
            system("start https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki");
        #elif __APPLE__
            system("open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki");
        #else
            system("xdg-open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki");
        #endif
    }
    
    if (ImGui::MenuItem("API Reference")) {
        // Open API reference in browser
        #ifdef _WIN32
            system("start https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki/API-Reference");
        #elif __APPLE__
            system("open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki/API-Reference");
        #else
            system("xdg-open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki/API-Reference");
        #endif
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Report Issue")) {
        // Open GitHub issues page
        #ifdef _WIN32
            system("start https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/issues");
        #elif __APPLE__
            system("open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/issues");
        #else
            system("xdg-open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/issues");
        #endif
    }
}

} // namespace UI
} // namespace Engine
