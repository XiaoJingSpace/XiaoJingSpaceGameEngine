#include "PreferencesWindow.h"
#include "../../EditorPrefs.h"
#include "../../ThemeManager.h"
#include "../../ShortcutManager.h"
#include "../../../Core/Log.h"
#include <imgui.h>
#include <cstring>

namespace Engine {
namespace UI {

PreferencesWindow::PreferencesWindow() {
    SetTitle("Preferences");
    SetSize(600, 500);
}

void PreferencesWindow::OnEnable() {
    LoadPreferences();
}

void PreferencesWindow::OnDisable() {
    SavePreferences();
}

void PreferencesWindow::LoadPreferences() {
    // Load from EditorPrefs
    autoSave_ = EditorPrefs::GetBool("Preferences.General.AutoSave", false);
    autoSaveInterval_ = EditorPrefs::GetInt("Preferences.General.AutoSaveInterval", 10);
    
    themeIndex_ = EditorPrefs::GetInt("Preferences.Appearance.Theme", 0);
    showGrid_ = EditorPrefs::GetBool("Preferences.Appearance.ShowGrid", true);
    showGizmos_ = EditorPrefs::GetBool("Preferences.Appearance.ShowGizmos", true);
    
    externalEditorPath_ = EditorPrefs::GetString("Preferences.CodeEditor.ExternalEditor", "");
    autoRefreshAssets_ = EditorPrefs::GetBool("Preferences.CodeEditor.AutoRefreshAssets", true);
    
    showFPS_ = EditorPrefs::GetBool("Preferences.Performance.ShowFPS", true);
    showStats_ = EditorPrefs::GetBool("Preferences.Performance.ShowStats", true);
}

void PreferencesWindow::SavePreferences() {
    // Save to EditorPrefs
    EditorPrefs::SetBool("Preferences.General.AutoSave", autoSave_);
    EditorPrefs::SetInt("Preferences.General.AutoSaveInterval", autoSaveInterval_);
    
    EditorPrefs::SetInt("Preferences.Appearance.Theme", themeIndex_);
    EditorPrefs::SetBool("Preferences.Appearance.ShowGrid", showGrid_);
    EditorPrefs::SetBool("Preferences.Appearance.ShowGizmos", showGizmos_);
    
    EditorPrefs::SetString("Preferences.CodeEditor.ExternalEditor", externalEditorPath_);
    EditorPrefs::SetBool("Preferences.CodeEditor.AutoRefreshAssets", autoRefreshAssets_);
    
    EditorPrefs::SetBool("Preferences.Performance.ShowFPS", showFPS_);
    EditorPrefs::SetBool("Preferences.Performance.ShowStats", showStats_);
    
    // Apply theme if changed
    if (themeIndex_ == 0) {
        ThemeManager::GetInstance().SetTheme(ThemeManager::ThemeType::Dark);
    } else if (themeIndex_ == 1) {
        ThemeManager::GetInstance().SetTheme(ThemeManager::ThemeType::Light);
    }
}

void PreferencesWindow::ApplyPreferences() {
    SavePreferences();
    Core::Log::Info("Preferences applied");
}

void PreferencesWindow::OnGUI() {
    if (ImGui::BeginTabBar("PreferencesTabs")) {
        // General Tab
        if (ImGui::BeginTabItem("General")) {
            RenderGeneralTab();
            ImGui::EndTabItem();
        }
        
        // Appearance Tab
        if (ImGui::BeginTabItem("Appearance")) {
            RenderAppearanceTab();
            ImGui::EndTabItem();
        }
        
        // Code Editor Tab
        if (ImGui::BeginTabItem("Code Editor")) {
            RenderCodeEditorTab();
            ImGui::EndTabItem();
        }
        
        // Performance Tab
        if (ImGui::BeginTabItem("Performance")) {
            RenderPerformanceTab();
            ImGui::EndTabItem();
        }
        
        // Shortcuts Tab
        if (ImGui::BeginTabItem("Shortcuts")) {
            RenderShortcutsTab();
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
    
    ImGui::Separator();
    
    // Buttons
    if (ImGui::Button("Apply", ImVec2(100, 0))) {
        ApplyPreferences();
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Revert")) {
        LoadPreferences();
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Close")) {
        SavePreferences();
        Close();
    }
}

void PreferencesWindow::RenderGeneralTab() {
    ImGui::Text("General Settings");
    ImGui::Separator();
    
    if (ImGui::Checkbox("Auto Save", &autoSave_)) {
        // Setting changed
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Automatically save scene at regular intervals");
        ImGui::EndTooltip();
    }
    
    if (autoSave_) {
        ImGui::Indent();
        if (ImGui::DragInt("Auto Save Interval (minutes)", &autoSaveInterval_, 1.0f, 1, 60)) {
            // Setting changed
        }
        ImGui::Unindent();
    }
}

void PreferencesWindow::RenderAppearanceTab() {
    ImGui::Text("Appearance Settings");
    ImGui::Separator();
    
    // Theme selection
    const char* themes[] = { "Dark", "Light", "Custom" };
    if (ImGui::Combo("Theme", &themeIndex_, themes, IM_ARRAYSIZE(themes))) {
        // Theme changed
    }
    
    ImGui::Separator();
    
    // Scene view settings
    ImGui::Text("Scene View");
    if (ImGui::Checkbox("Show Grid", &showGrid_)) {
        // Setting changed
    }
    if (ImGui::Checkbox("Show Gizmos", &showGizmos_)) {
        // Setting changed
    }
}

void PreferencesWindow::RenderCodeEditorTab() {
    ImGui::Text("Code Editor Settings");
    ImGui::Separator();
    
    // External editor path
    static char editorPathBuffer[512] = {0};
    if (externalEditorPath_.empty()) {
        strncpy_s(editorPathBuffer, sizeof(editorPathBuffer), "", _TRUNCATE);
    } else {
        strncpy_s(editorPathBuffer, sizeof(editorPathBuffer), externalEditorPath_.c_str(), _TRUNCATE);
    }
    
    ImGui::Text("External Editor:");
    if (ImGui::InputText("##EditorPath", editorPathBuffer, sizeof(editorPathBuffer))) {
        externalEditorPath_ = editorPathBuffer;
    }
    ImGui::SameLine();
    if (ImGui::Button("Browse...")) {
        // TODO: Show file dialog to select editor
        Core::Log::Info("Browse for external editor (file dialog not yet implemented)");
    }
    
    ImGui::Separator();
    
    if (ImGui::Checkbox("Auto Refresh Assets", &autoRefreshAssets_)) {
        // Setting changed
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Automatically refresh asset database when files change");
        ImGui::EndTooltip();
    }
}

void PreferencesWindow::RenderPerformanceTab() {
    ImGui::Text("Performance Display");
    ImGui::Separator();
    
    if (ImGui::Checkbox("Show FPS", &showFPS_)) {
        // Setting changed
    }
    
    if (ImGui::Checkbox("Show Statistics", &showStats_)) {
        // Setting changed
    }
}

void PreferencesWindow::RenderShortcutsTab() {
    ImGui::Text("Keyboard Shortcuts");
    ImGui::Separator();
    
    auto& shortcutManager = ShortcutManager::GetInstance();
    auto shortcuts = shortcutManager.GetAllShortcuts();
    
    if (ImGui::BeginTable("Shortcuts", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Shortcut", ImGuiTableColumnFlags_WidthFixed, 200);
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 100);
        ImGui::TableHeadersRow();
        
        for (const auto& pair : shortcuts) {
            ImGui::TableNextRow();
            
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%s", pair.first.c_str());
            
            ImGui::TableSetColumnIndex(1);
            std::string shortcutStr = shortcutManager.GetShortcutString(pair.first);
            ImGui::Text("%s", shortcutStr.c_str());
            
            ImGui::TableSetColumnIndex(2);
            if (ImGui::SmallButton("Edit")) {
                editingShortcut_ = true;
                editingShortcutName_ = pair.first;
            }
        }
        
        ImGui::EndTable();
    }
    
    // Edit shortcut dialog
    if (editingShortcut_) {
        ImGui::OpenPopup("Edit Shortcut");
    }
    
    if (ImGui::BeginPopupModal("Edit Shortcut", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Editing: %s", editingShortcutName_.c_str());
        ImGui::Text("Press keys to set new shortcut...");
        ImGui::Text("(Not fully implemented)");
        
        if (ImGui::Button("Cancel")) {
            editingShortcut_ = false;
            editingShortcutName_.clear();
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
}

} // namespace UI
} // namespace Engine
