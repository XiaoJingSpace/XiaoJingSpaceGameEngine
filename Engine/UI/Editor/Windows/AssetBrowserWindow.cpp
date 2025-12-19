#include "AssetBrowserWindow.h"
#include "../IconManager.h"
#include <imgui.h>
#include <filesystem>
#include <algorithm>
#include <cstring>
#include <cctype>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

AssetBrowserWindow::AssetBrowserWindow() {
    SetTitle("Asset Browser");
    SetSize(800, 600);
    memset(searchFilter_, 0, sizeof(searchFilter_));
    currentDirectory_ = "Assets";
}

void AssetBrowserWindow::OnEnable() {
    if (!fs::exists(currentDirectory_)) {
        currentDirectory_ = "Assets";
    }
}

void AssetBrowserWindow::OnGUI() {
    // Search bar
    ImGui::PushItemWidth(-1);
    if (ImGui::InputText("##Search", searchFilter_, sizeof(searchFilter_))) {
        // Filter changed
    }
    ImGui::PopItemWidth();
    
    ImGui::Separator();
    
    // Two column layout
    ImGui::BeginChild("LeftPanel", ImVec2(200, 0), true);
    RenderDirectoryTree(currentDirectory_);
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    ImGui::BeginChild("RightPanel", ImVec2(0, 0), true);
    RenderAssetList(selectedPath_.empty() ? currentDirectory_ : selectedPath_);
    ImGui::EndChild();
}

void AssetBrowserWindow::RenderDirectoryTree(const std::string& path, int depth) {
    if (!fs::exists(path) || !fs::is_directory(path)) {
        return;
    }
    
    try {
        for (const auto& entry : fs::directory_iterator(path)) {
            if (!entry.is_directory()) {
                continue;
            }
            
            // Indentation
            for (int i = 0; i < depth; ++i) {
                ImGui::Indent();
            }
            
            std::string dirName = entry.path().filename().string();
            bool isSelected = (selectedPath_ == entry.path().string());
            
            ImGui::PushID(entry.path().string().c_str());
            
            if (ImGui::Selectable("📁", false, 0, ImVec2(20, 0))) {
                selectedPath_ = entry.path().string();
            }
            ImGui::SameLine();
            
            if (ImGui::Selectable(dirName.c_str(), isSelected)) {
                selectedPath_ = entry.path().string();
            }
            
            ImGui::PopID();
            
            // Unindent
            for (int i = 0; i < depth; ++i) {
                ImGui::Unindent();
            }
            
            // Recursively render subdirectories
            RenderDirectoryTree(entry.path().string(), depth + 1);
        }
    } catch (const std::exception& e) {
        // Ignore errors
    }
}

void AssetBrowserWindow::RenderAssetList(const std::string& path) {
    if (!fs::exists(path) || !fs::is_directory(path)) {
        return;
    }
    
    try {
        std::vector<fs::path> files;
        
        for (const auto& entry : fs::directory_iterator(path)) {
            if (entry.is_regular_file() && MatchesFilter(entry.path().filename().string())) {
                files.push_back(entry.path());
            }
        }
        
        std::sort(files.begin(), files.end());
        
        for (const auto& file : files) {
            ImGui::PushID(file.string().c_str());
            
            std::string ext = file.extension().string();
            
            // Get icon texture ID from IconManager
            auto& iconManager = IconManager::GetInstance();
            void* iconTextureID = iconManager.GetImGuiTextureIDForExtension(ext);
            
            // Render icon
            if (iconTextureID) {
                ImGui::Image(iconTextureID, ImVec2(16, 16));
            } else {
                // Fallback to emoji
                const char* icon = "📄";
                if (ext == ".prefab") {
                    icon = "📦";
                } else if (ext == ".png" || ext == ".jpg" || ext == ".jpeg") {
                    icon = "🖼";
                } else if (ext == ".shader") {
                    icon = "🔧";
                } else if (ext == ".mat" || ext == ".material") {
                    icon = "🎨";
                }
                ImGui::Text("%s", icon);
            }
            ImGui::SameLine();
            
            if (ImGui::Selectable(file.filename().string().c_str(), false)) {
                // File selected
            }
            
            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Open")) {
                    // TODO: Open asset
                }
                if (ImGui::MenuItem("Show in Explorer")) {
                    // TODO: Show in file explorer
                }
                ImGui::EndPopup();
            }
            
            ImGui::PopID();
        }
    } catch (const std::exception& e) {
        ImGui::Text("Error: %s", e.what());
    }
}

bool AssetBrowserWindow::MatchesFilter(const std::string& name) const {
    if (strlen(searchFilter_) == 0) {
        return true;
    }
    
    std::string nameLower = name;
    std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
    
    std::string filterLower = searchFilter_;
    std::transform(filterLower.begin(), filterLower.end(), filterLower.begin(), ::tolower);
    
    return nameLower.find(filterLower) != std::string::npos;
}

} // namespace UI
} // namespace Engine
