#pragma once

#include "../EditorWindow.h"
#include "../../../Core/Project/ProjectSettings.h"
#include <string>

namespace Engine {
namespace UI {

/**
 * @brief Settings Window
 * 
 * Displays and edits project settings
 */
class SettingsWindow : public EditorWindow {
public:
    SettingsWindow();
    ~SettingsWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    Core::Project::ProjectSettings* settings_;
    
    // UI state
    char projectNameBuffer_[256];
    char projectVersionBuffer_[256];
    char companyNameBuffer_[256];
    char defaultSceneBuffer_[256];
    char assetsPathBuffer_[256];
    
    bool hasChanges_ = false;
    
    void LoadSettings();
    void SaveSettings();
    void ApplyChanges();
};

} // namespace UI
} // namespace Engine
