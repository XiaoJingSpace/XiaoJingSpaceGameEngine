#include "SettingsWindow.h"
#include "../../../Core/Project/ProjectSettings.h"
#include "../../../Core/Log.h"
#include <imgui.h>
#include <cstring>

namespace Engine {
namespace UI {

SettingsWindow::SettingsWindow() {
    SetTitle("Project Settings");
    SetSize(600, 500);
    settings_ = &Core::Project::ProjectSettings::GetInstance();
}

void SettingsWindow::OnEnable() {
    LoadSettings();
    hasChanges_ = false;
}

void SettingsWindow::OnDisable() {
    if (hasChanges_) {
        SaveSettings();
    }
}

void SettingsWindow::LoadSettings() {
    auto& s = *settings_;
    
    strncpy_s(projectNameBuffer_, sizeof(projectNameBuffer_), s.projectName.c_str(), _TRUNCATE);
    strncpy_s(projectVersionBuffer_, sizeof(projectVersionBuffer_), s.projectVersion.c_str(), _TRUNCATE);
    strncpy_s(companyNameBuffer_, sizeof(companyNameBuffer_), s.companyName.c_str(), _TRUNCATE);
    strncpy_s(defaultSceneBuffer_, sizeof(defaultSceneBuffer_), s.defaultScenePath.c_str(), _TRUNCATE);
    strncpy_s(assetsPathBuffer_, sizeof(assetsPathBuffer_), s.assetsPath.c_str(), _TRUNCATE);
}

void SettingsWindow::SaveSettings() {
    auto& s = *settings_;
    
    s.projectName = projectNameBuffer_;
    s.projectVersion = projectVersionBuffer_;
    s.companyName = companyNameBuffer_;
    s.defaultScenePath = defaultSceneBuffer_;
    s.assetsPath = assetsPathBuffer_;
    
    // Save to file
    if (!s.GetSettingsPath().empty()) {
        s.SaveToFile(s.GetSettingsPath());
    }
    
    hasChanges_ = false;
}

void SettingsWindow::OnGUI() {
    if (ImGui::BeginTabBar("SettingsTabs")) {
        // Project Settings Tab
        if (ImGui::BeginTabItem("Project")) {
            ImGui::Text("Project Information");
            ImGui::Separator();
            
            ImGui::Text("Project Name:");
            if (ImGui::InputText("##ProjectName", projectNameBuffer_, sizeof(projectNameBuffer_))) {
                hasChanges_ = true;
            }
            
            ImGui::Text("Version:");
            if (ImGui::InputText("##Version", projectVersionBuffer_, sizeof(projectVersionBuffer_))) {
                hasChanges_ = true;
            }
            
            ImGui::Text("Company Name:");
            if (ImGui::InputText("##Company", companyNameBuffer_, sizeof(companyNameBuffer_))) {
                hasChanges_ = true;
            }
            
            ImGui::Separator();
            
            ImGui::Text("Default Scene:");
            if (ImGui::InputText("##DefaultScene", defaultSceneBuffer_, sizeof(defaultSceneBuffer_))) {
                hasChanges_ = true;
            }
            
            ImGui::Text("Assets Path:");
            if (ImGui::InputText("##AssetsPath", assetsPathBuffer_, sizeof(assetsPathBuffer_))) {
                hasChanges_ = true;
            }
            
            ImGui::EndTabItem();
        }
        
        // Editor Settings Tab
        if (ImGui::BeginTabItem("Editor")) {
            ImGui::Text("Editor Settings");
            ImGui::Separator();
            ImGui::Text("Editor settings will be available here.");
            ImGui::EndTabItem();
        }
        
        // Graphics Settings Tab
        if (ImGui::BeginTabItem("Graphics")) {
            ImGui::Text("Graphics Settings");
            ImGui::Separator();
            ImGui::Text("Graphics settings will be available here.");
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
    
    ImGui::Separator();
    
    // Buttons
    if (hasChanges_) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "* Unsaved changes");
        ImGui::SameLine();
    }
    
    if (ImGui::Button("Apply")) {
        ApplyChanges();
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Revert")) {
        LoadSettings();
        hasChanges_ = false;
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Close")) {
        if (hasChanges_) {
            SaveSettings();
        }
        Close();
    }
}

void SettingsWindow::ApplyChanges() {
    SaveSettings();
}

} // namespace UI
} // namespace Engine
