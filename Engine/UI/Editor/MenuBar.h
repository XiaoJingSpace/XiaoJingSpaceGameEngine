#pragma once

namespace Engine {
namespace UI {

/**
 * @brief Editor Menu Bar
 * 
 * Unity-style menu bar with File, Edit, GameObject, Component, Window, Help menus.
 */
class MenuBar {
public:
    MenuBar();
    ~MenuBar() = default;
    
    /**
     * @brief Render the menu bar
     */
    void Render();
    
private:
    /**
     * @brief Render File menu
     */
    void RenderFileMenu();
    
    /**
     * @brief Current scene file path
     */
    std::string currentScenePath_;
    
    /**
     * @brief Show file dialog for opening scene
     */
    void ShowOpenSceneDialog();
    
    /**
     * @brief Show file dialog for saving scene
     */
    void ShowSaveSceneDialog();
    
    /**
     * @brief Render Edit menu
     */
    void RenderEditMenu();
    
    /**
     * @brief Render GameObject menu
     */
    void RenderGameObjectMenu();
    
    /**
     * @brief Render Component menu
     */
    void RenderComponentMenu();
    
    /**
     * @brief Render Window menu
     */
    void RenderWindowMenu();
    
    /**
     * @brief Render Help menu
     */
    void RenderHelpMenu();
};

} // namespace UI
} // namespace Engine
