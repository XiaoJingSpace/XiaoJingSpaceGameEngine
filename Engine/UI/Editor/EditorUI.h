#pragma once

#include "HierarchyPanel.h"
#include "InspectorPanel.h"
#include "ConsolePanel.h"
#include "ProjectPanel.h"
#include "SceneViewPanel.h"
#include "GameViewPanel.h"
#include "Toolbar.h"
#include "MenuBar.h"
#include "SelectionManager.h"
#include <memory>

namespace Engine {
namespace UI {

/**
 * @brief Editor UI Manager
 * 
 * Main entry point for Unity Editor style UI.
 * Manages all editor panels (Hierarchy, Inspector, etc.)
 */
class EditorUI {
public:
    EditorUI();
    ~EditorUI();
    
    /**
     * @brief Initialize the editor UI system
     */
    void Initialize();
    
    /**
     * @brief Shutdown the editor UI system
     */
    void Shutdown();
    
    /**
     * @brief Render all editor panels
     * Call this every frame in the main render loop
     */
    void Render();
    
    /**
     * @brief Get Hierarchy panel
     */
    HierarchyPanel& GetHierarchyPanel() { return hierarchyPanel_; }
    
    /**
     * @brief Get Inspector panel
     */
    InspectorPanel& GetInspectorPanel() { return inspectorPanel_; }
    
    /**
     * @brief Get Console panel
     */
    ConsolePanel& GetConsolePanel() { return consolePanel_; }
    
    /**
     * @brief Get Project panel
     */
    ProjectPanel& GetProjectPanel() { return projectPanel_; }
    
    /**
     * @brief Get Scene View panel
     */
    SceneViewPanel& GetSceneViewPanel() { return sceneViewPanel_; }
    
    /**
     * @brief Get Game View panel
     */
    GameViewPanel& GetGameViewPanel() { return gameViewPanel_; }
    
    /**
     * @brief Get Toolbar
     */
    Toolbar& GetToolbar() { return toolbar_; }
    
    /**
     * @brief Set the current active scene
     * This must be called before rendering to provide scene data to the editor
     */
    void SetCurrentScene(class Scene* scene);
    
    /**
     * @brief Show/Hide panels
     */
    void SetPanelVisible(const std::string& panelName, bool visible);
    bool IsPanelVisible(const std::string& panelName) const;
    
private:
    // Panels
    HierarchyPanel hierarchyPanel_;
    InspectorPanel inspectorPanel_;
    ConsolePanel consolePanel_;
    ProjectPanel projectPanel_;
    SceneViewPanel sceneViewPanel_;
    GameViewPanel gameViewPanel_;
    
    // UI elements
    Toolbar toolbar_;
    MenuBar menuBar_;
    
    bool initialized_ = false;
    bool dockingEnabled_ = false;
    
    // Panel visibility
    bool sceneViewVisible_ = true;
    bool gameViewVisible_ = true;
    bool inspectorVisible_ = true;
    bool hierarchyVisible_ = true;
    bool projectVisible_ = true;
    bool consoleVisible_ = true;
};

} // namespace UI
} // namespace Engine
