#pragma once

#include "../EditorWindow.h"
#include "../ThemeManager.h"
#include "../ShortcutManager.h"
#include <string>

namespace Engine {
namespace UI {

/**
 * @brief Preferences Window
 * 
 * Editor preferences (not project settings)
 * Similar to Unity's Preferences window
 */
class PreferencesWindow : public EditorWindow {
public:
    PreferencesWindow();
    ~PreferencesWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // General settings
    bool autoSave_ = false;
    int autoSaveInterval_ = 10; // minutes
    
    // Appearance
    int themeIndex_ = 0; // 0=Dark, 1=Light, 2=Custom
    bool showGrid_ = true;
    bool showGizmos_ = true;
    
    // Code editor
    std::string externalEditorPath_;
    bool autoRefreshAssets_ = true;
    
    // Performance
    bool showFPS_ = true;
    bool showStats_ = true;
    
    // Shortcuts
    bool editingShortcut_ = false;
    std::string editingShortcutName_;
    
    void RenderGeneralTab();
    void RenderAppearanceTab();
    void RenderCodeEditorTab();
    void RenderPerformanceTab();
    void RenderShortcutsTab();
    
    void LoadPreferences();
    void SavePreferences();
    void ApplyPreferences();
};

} // namespace UI
} // namespace Engine
