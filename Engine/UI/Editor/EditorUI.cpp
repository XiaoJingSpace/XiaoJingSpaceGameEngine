#include "EditorUI.h"
#include "EditorAPI.h"
#include "EditorWindow.h"
#include "EditorWindowManager.h"
#include "ShortcutManager.h"
#include "IconManager.h"
#include "Windows/AboutWindow.h"
#include "Windows/SettingsWindow.h"
#include "Windows/PreferencesWindow.h"
#include "Windows/AssetBrowserWindow.h"
#include "BuildSettings/BuildSettingsPanel.h"
#include "../../Core/Scene/Scene.h"
#include "../../Core/Log.h"
#include <imgui.h>

namespace Engine {
namespace UI {

EditorUI::EditorUI() {
    // Initialize panels with default titles
    hierarchyPanel_.SetTitle("Hierarchy");
    inspectorPanel_.SetTitle("Inspector");
    consolePanel_.SetTitle("Console");
    projectPanel_.SetTitle("Project");
    sceneViewPanel_.SetTitle("Scene");
    gameViewPanel_.SetTitle("Game");
}

EditorUI::~EditorUI() {
    Shutdown();
}

void EditorUI::Initialize() {
    if (initialized_) {
        return;
    }
    
    // Initialize IconManager
    IconManager::GetInstance().Initialize();
    
    // Initialize Log system with ConsolePanel
    Core::Log::Initialize(&consolePanel_);
    
    // Enable ImGui docking
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    dockingEnabled_ = true;
    
    // Register selection change callbacks
    SelectionManager::GetInstance().RegisterSelectionChangedCallback(
        [this](EntityID entityId) {
            // Panels will automatically update on next Render() call
            // This callback can be used for additional logic if needed
        }
    );
    
    // Register editor windows
    auto& windowManager = EditorWindowManager::GetInstance();
    windowManager.RegisterWindow<AboutWindow>("Window/About", "About");
    windowManager.RegisterWindow<SettingsWindow>("Window/Project Settings", "Project Settings");
    windowManager.RegisterWindow<PreferencesWindow>("Window/Preferences", "Preferences");
    windowManager.RegisterWindow<AssetBrowserWindow>("Window/Asset Browser", "Asset Browser");
    windowManager.RegisterWindow<BuildSettingsPanel>("Window/Build Settings", "Build Settings");
    
    // Register default shortcuts
    auto& shortcutManager = ShortcutManager::GetInstance();
    shortcutManager.RegisterShortcut("Undo", 
        {Input::KeyCode::LeftControl, Input::KeyCode::Z},
        []() { UndoSystem::GetInstance().Undo(); },
        "Undo");
    shortcutManager.RegisterShortcut("Redo",
        {Input::KeyCode::LeftControl, Input::KeyCode::Y},
        []() { UndoSystem::GetInstance().Redo(); },
        "Redo");
    
    // Register default menu items using MenuItemRegistry
    // Note: MenuItemRegistry uses static methods
    
    // Register File menu items
    MenuItemRegistry::RegisterMenuItem("File/New Scene", 
        []() { 
            auto newScene = std::make_unique<Core::Scene>("New Scene");
            Application::Get().SetScene(std::move(newScene));
            auto* editorUI = Application::Get().GetEditorUI();
            if (editorUI) {
                editorUI->SetCurrentScene(Application::Get().GetScene());
            }
            Core::Log::Info("New scene created");
        },
        MenuItemRegistry::Priority::Normal, "Ctrl+N");
    
    MenuItemRegistry::RegisterMenuItem("File/Open Scene",
        []() {
            // TODO: Show open dialog
        },
        MenuItemRegistry::Priority::Normal, "Ctrl+O");
    
    MenuItemRegistry::RegisterMenuItem("File/Save Scene",
        []() {
            // TODO: Save scene
        },
        MenuItemRegistry::Priority::Normal, "Ctrl+S");
    
    // Register Edit menu items
    MenuItemRegistry::RegisterMenuItem("Edit/Undo",
        []() { UndoSystem::GetInstance().Undo(); },
        MenuItemRegistry::Priority::Normal, "Ctrl+Z");
    
    MenuItemRegistry::RegisterMenuItem("Edit/Redo",
        []() { UndoSystem::GetInstance().Redo(); },
        MenuItemRegistry::Priority::Normal, "Ctrl+Y");
    
    initialized_ = true;
}

void EditorUI::SetCurrentScene(Scene* scene) {
    EditorAPI::SetCurrentScene(scene);
}

void EditorUI::Shutdown() {
    if (!initialized_) {
        return;
    }
    
    // Shutdown Log system
    Core::Log::Shutdown();
    
    // Shutdown IconManager
    IconManager::GetInstance().Shutdown();
    
    // Clear selection
    SelectionManager::GetInstance().ClearSelection();
    
    initialized_ = false;
}

void EditorUI::Render() {
    if (!initialized_) {
        return;
    }
    
    // Update shortcuts
    ShortcutManager::GetInstance().Update();
    
    // Render menu bar (always at top)
    menuBar_.Render();
    
    // Render toolbar (below menu bar)
    toolbar_.Render();
    
    // Setup docking space
    if (dockingEnabled_) {
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::SetNextWindowViewport(viewport->ID);
        
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_MenuBar | 
                                       ImGuiWindowFlags_NoDocking |
                                       ImGuiWindowFlags_NoTitleBar |
                                       ImGuiWindowFlags_NoCollapse |
                                       ImGuiWindowFlags_NoResize |
                                       ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoBringToFrontOnFocus |
                                       ImGuiWindowFlags_NoNavFocus;
        
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        
        ImGui::Begin("DockSpace", nullptr, windowFlags);
        ImGui::PopStyleVar(3);
        
        // Create dock space
        ImGuiID dockspaceId = ImGui::GetID("MainDockSpace");
        ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_PassthruCentralNode);
        
        ImGui::End();
    }
    
    // Render all panels (they will dock automatically)
    if (sceneViewVisible_) {
        sceneViewPanel_.Render();
    }
    if (gameViewVisible_) {
        gameViewPanel_.Render();
    }
    if (hierarchyVisible_) {
        hierarchyPanel_.Render();
    }
    if (inspectorVisible_) {
        inspectorPanel_.Render();
    }
    if (projectVisible_) {
        projectPanel_.Render();
    }
    if (consoleVisible_) {
        consolePanel_.Render();
    }
    
    // Render editor windows
    EditorWindowManager::GetInstance().RenderWindows();
    
    // Update Game View play state
    gameViewPanel_.SetIsPlaying(toolbar_.IsPlaying());
    
    // Clear console on play if enabled
    if (toolbar_.IsPlaying() && consolePanel_.ShouldClearOnPlay()) {
        static bool wasPlaying = false;
        if (!wasPlaying) {
            consolePanel_.Clear();
            wasPlaying = true;
        }
    } else {
        wasPlaying = false;
    }
}

void EditorUI::SetPanelVisible(const std::string& panelName, bool visible) {
    if (panelName == "Scene") {
        sceneViewVisible_ = visible;
    } else if (panelName == "Game") {
        gameViewVisible_ = visible;
    } else if (panelName == "Inspector") {
        inspectorVisible_ = visible;
    } else if (panelName == "Hierarchy") {
        hierarchyVisible_ = visible;
    } else if (panelName == "Project") {
        projectVisible_ = visible;
    } else if (panelName == "Console") {
        consoleVisible_ = visible;
    }
}

bool EditorUI::IsPanelVisible(const std::string& panelName) const {
    if (panelName == "Scene") {
        return sceneViewVisible_;
    } else if (panelName == "Game") {
        return gameViewVisible_;
    } else if (panelName == "Inspector") {
        return inspectorVisible_;
    } else if (panelName == "Hierarchy") {
        return hierarchyVisible_;
    } else if (panelName == "Project") {
        return projectVisible_;
    } else if (panelName == "Console") {
        return consoleVisible_;
    }
    return false;
}

} // namespace UI
} // namespace Engine
