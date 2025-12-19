#include "FileDialog.h"
#include "../../Core/Log.h"
#include "../../Platform/PlatformManager.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <filesystem>
#include <algorithm>
#include <sstream>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

// Static state for ImGui file dialog
static bool showImGuiFileDialog_ = false;
static std::string dialogTitle_;
static std::string currentPath_;
static std::string selectedFile_;
static std::vector<std::string> selectedFiles_;
static std::string extensionFilter_;
static bool isSaveDialog_ = false;
static bool multiSelect_ = false;
static FileDialogResult dialogResult_;
static bool dialogResultReady_ = false;

FileDialogResult FileDialog::ShowOpenFileDialog(
    const std::string& title,
    const std::string& defaultPath,
    const std::string& extensionFilter,
    bool multiSelect) {
    
    // Try to use native file dialog first
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (platform && platform->ShowOpenFileDialog) {
        // Use platform-specific native dialog
        // TODO: Implement platform-specific file dialogs
    }
    
    // Fallback to ImGui file dialog
    return ShowImGuiFileDialog(title, defaultPath, extensionFilter, false, multiSelect);
}

FileDialogResult FileDialog::ShowSaveFileDialog(
    const std::string& title,
    const std::string& defaultPath,
    const std::string& defaultName,
    const std::string& extensionFilter) {
    
    // Try to use native file dialog first
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (platform && platform->ShowSaveFileDialog) {
        // Use platform-specific native dialog
        // TODO: Implement platform-specific file dialogs
    }
    
    // Fallback to ImGui file dialog
    std::string fullPath = defaultPath;
    if (!defaultName.empty()) {
        if (!fullPath.empty() && fullPath.back() != '/' && fullPath.back() != '\\') {
            fullPath += "/";
        }
        fullPath += defaultName;
    }
    
    return ShowImGuiFileDialog(title, fullPath, extensionFilter, true, false);
}

FileDialogResult FileDialog::ShowSelectFolderDialog(
    const std::string& title,
    const std::string& defaultPath) {
    
    // Try to use native folder dialog first
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (platform && platform->ShowSelectFolderDialog) {
        // Use platform-specific native dialog
        // TODO: Implement platform-specific folder dialogs
    }
    
    // Fallback to ImGui folder dialog
    return ShowImGuiFileDialog(title, defaultPath, "", false, false);
}

FileDialogResult FileDialog::ShowImGuiFileDialog(
    const std::string& title,
    const std::string& defaultPath,
    const std::string& extensionFilter,
    bool isSaveDialog,
    bool multiSelect) {
    
    // Initialize dialog state
    dialogTitle_ = title;
    currentPath_ = defaultPath.empty() ? "." : defaultPath;
    selectedFile_.clear();
    selectedFiles_.clear();
    extensionFilter_ = extensionFilter;
    isSaveDialog_ = isSaveDialog;
    multiSelect_ = multiSelect;
    dialogResultReady_ = false;
    showImGuiFileDialog_ = true;
    
    // Normalize path
    try {
        if (fs::exists(currentPath_)) {
            if (fs::is_directory(currentPath_)) {
                currentPath_ = fs::absolute(currentPath_).string();
            } else {
                currentPath_ = fs::absolute(currentPath_).parent_path().string();
                selectedFile_ = fs::path(defaultPath).filename().string();
            }
        } else {
            currentPath_ = fs::absolute(".").string();
        }
    } catch (...) {
        currentPath_ = ".";
    }
    
    // Show modal dialog
    ImGui::OpenPopup(title.c_str());
    
    // Render dialog (this will be called from main render loop)
    // For now, return a result that indicates the dialog should be shown
    // The actual result will be set when the dialog is closed
    
    // Note: In a full implementation, this would be modal and block until closed
    // For now, we'll use a polling approach where the caller checks IsDialogOpen()
    
    FileDialogResult result;
    result.cancelled = true; // Default to cancelled until dialog completes
    
    // Render the dialog immediately
    if (ImGui::BeginPopupModal(title.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        // Current path display
        ImGui::Text("Path: %s", currentPath_.c_str());
        
        // Navigation buttons
        if (ImGui::Button("Up")) {
            try {
                fs::path parent = fs::path(currentPath_).parent_path();
                if (!parent.empty() && parent != currentPath_) {
                    currentPath_ = parent.string();
                    selectedFile_.clear();
                }
            } catch (...) {
                // Ignore errors
            }
        }
        ImGui::SameLine();
        
        // Path input
        static char pathBuffer[512] = {0};
        strncpy_s(pathBuffer, sizeof(pathBuffer), currentPath_.c_str(), _TRUNCATE);
        ImGui::PushItemWidth(300);
        if (ImGui::InputText("##Path", pathBuffer, sizeof(pathBuffer), ImGuiInputTextFlags_EnterReturnsTrue)) {
            if (fs::exists(pathBuffer) && fs::is_directory(pathBuffer)) {
                currentPath_ = pathBuffer;
            }
        }
        ImGui::PopItemWidth();
        
        ImGui::Separator();
        
        // File list
        ImGui::BeginChild("FileList", ImVec2(500, 300), true);
        
        try {
            // Parent directory
            if (fs::exists(currentPath_)) {
                fs::path parent = fs::path(currentPath_).parent_path();
                if (!parent.empty() && parent != currentPath_) {
                    if (ImGui::Selectable("..", false)) {
                        currentPath_ = parent.string();
                        selectedFile_.clear();
                    }
                }
            }
            
            // List files and directories
            if (fs::exists(currentPath_) && fs::is_directory(currentPath_)) {
                for (const auto& entry : fs::directory_iterator(currentPath_)) {
                    try {
                        bool isDir = entry.is_directory();
                        std::string name = entry.path().filename().string();
                        
                        // Apply extension filter
                        if (!isDir && !extensionFilter_.empty()) {
                            std::string ext = entry.path().extension().string();
                            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                            
                            // Parse filter
                            auto filters = ParseExtensionFilter(extensionFilter_);
                            bool matches = false;
                            for (const auto& filter : filters) {
                                std::string filterExt = filter.second;
                                if (filterExt == "*.*" || filterExt == "*") {
                                    matches = true;
                                    break;
                                }
                                if (filterExt.find(ext) != std::string::npos) {
                                    matches = true;
                                    break;
                                }
                            }
                            
                            if (!matches) {
                                continue;
                            }
                        }
                        
                        // Display entry
                        std::string displayName = isDir ? ("[DIR] " + name) : name;
                        bool isSelected = (selectedFile_ == name);
                        
                        if (ImGui::Selectable(displayName.c_str(), isSelected)) {
                            if (isDir) {
                                // Navigate into directory
                                currentPath_ = entry.path().string();
                                selectedFile_.clear();
                            } else {
                                // Select file
                                selectedFile_ = name;
                                if (!multiSelect_) {
                                    selectedFiles_.clear();
                                    selectedFiles_.push_back((fs::path(currentPath_) / name).string());
                                } else {
                                    // Toggle selection
                                    auto it = std::find(selectedFiles_.begin(), selectedFiles_.end(), 
                                                       (fs::path(currentPath_) / name).string());
                                    if (it != selectedFiles_.end()) {
                                        selectedFiles_.erase(it);
                                    } else {
                                        selectedFiles_.push_back((fs::path(currentPath_) / name).string());
                                    }
                                }
                            }
                        }
                    } catch (...) {
                        // Skip entries that can't be accessed
                    }
                }
            }
        } catch (const std::exception& e) {
            ImGui::Text("Error reading directory: %s", e.what());
        }
        
        ImGui::EndChild();
        
        ImGui::Separator();
        
        // File name input (for save dialog)
        if (isSaveDialog_) {
            static char fileNameBuffer[256] = {0};
            if (selectedFile_.empty()) {
                strncpy_s(fileNameBuffer, sizeof(fileNameBuffer), "", _TRUNCATE);
            } else {
                strncpy_s(fileNameBuffer, sizeof(fileNameBuffer), selectedFile_.c_str(), _TRUNCATE);
            }
            
            ImGui::Text("File Name:");
            ImGui::SameLine();
            ImGui::PushItemWidth(300);
            ImGui::InputText("##FileName", fileNameBuffer, sizeof(fileNameBuffer));
            ImGui::PopItemWidth();
            
            if (!std::string(fileNameBuffer).empty()) {
                selectedFile_ = fileNameBuffer;
            }
        }
        
        // Buttons
        std::string buttonText = isSaveDialog_ ? "Save" : "Open";
        if (ImGui::Button(buttonText.c_str(), ImVec2(100, 0))) {
            if (!selectedFile_.empty() || !selectedFiles_.empty()) {
                if (multiSelect_ && !selectedFiles_.empty()) {
                    dialogResult_.cancelled = false;
                    dialogResult_.filePaths = selectedFiles_;
                    if (!selectedFiles_.empty()) {
                        dialogResult_.filePath = selectedFiles_[0];
                    }
                } else if (!selectedFile_.empty()) {
                    dialogResult_.cancelled = false;
                    dialogResult_.filePath = (fs::path(currentPath_) / selectedFile_).string();
                } else if (isSaveDialog_) {
                    // For save dialog, use file name from input
                    std::string fileName = fileNameBuffer;
                    if (!fileName.empty()) {
                        dialogResult_.cancelled = false;
                        dialogResult_.filePath = (fs::path(currentPath_) / fileName).string();
                    }
                }
                
                if (!dialogResult_.cancelled) {
                    dialogResultReady_ = true;
                    showImGuiFileDialog_ = false;
                    ImGui::CloseCurrentPopup();
                }
            }
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100, 0))) {
            dialogResult_.cancelled = true;
            dialogResultReady_ = true;
            showImGuiFileDialog_ = false;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
    
    if (dialogResultReady_) {
        return dialogResult_;
    }
    
    return FileDialogResult(true); // Still showing, return cancelled for now
}

std::vector<std::pair<std::string, std::string>> FileDialog::ParseExtensionFilter(const std::string& filter) {
    std::vector<std::pair<std::string, std::string>> result;
    
    if (filter.empty()) {
        return result;
    }
    
    // Parse format: "Description1 (*.ext1)|*.ext1|Description2 (*.ext2)|*.ext2"
    std::istringstream iss(filter);
    std::string token;
    
    while (std::getline(iss, token, '|')) {
        if (token.empty()) continue;
        
        // Find description and extension
        size_t descEnd = token.find('(');
        if (descEnd != std::string::npos) {
            std::string description = token.substr(0, descEnd);
            // Trim whitespace
            description.erase(0, description.find_first_not_of(" \t"));
            description.erase(description.find_last_not_of(" \t") + 1);
            
            size_t extStart = descEnd + 1;
            size_t extEnd = token.find(')', extStart);
            if (extEnd != std::string::npos) {
                std::string extension = token.substr(extStart, extEnd - extStart);
                result.push_back({description, extension});
            }
        }
    }
    
    return result;
}

} // namespace UI
} // namespace Engine
