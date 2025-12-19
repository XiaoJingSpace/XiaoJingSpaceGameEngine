#include "ProjectPanel.h"
#include "EditorUtility.h"
#include "../../Core/Serialization/JSONSerializer.h"
#include "../../Core/Serialization/JSONDeserializer.h"
#include "IconManager.h"
#include "AssetPreview.h"
#include "FileOperations.h"
#include "SelectionManager.h"
#include "AssetTagManager.h"
#include "../../Asset/PrefabAsset.h"
#include "../../Asset/PrefabManager.h"
#include "../../Asset/AssetManager.h"
#include "../../Asset/AssetDatabase.h"
#include "../../Asset/TextureAsset.h"
#include "../../Asset/TextureManager.h"
#include "../../Asset/MeshAsset.h"
#include "../../Core/Scene/Scene.h"
#include "../../Core/Log.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Utils/GUID.h"
#include "../../Application/Application.h"
#include <imgui.h>
#include <algorithm>
#include <cstring>
#include <cctype>
#include <filesystem>
#include <set>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <chrono>
#include <ctime>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

ProjectPanel::ProjectPanel() 
    : assetPreview_(std::make_unique<AssetPreview>())
    , previewFilePath_()
    , renamePath_()
    , isRenaming_(false)
    , deletePath_()
    , showDeleteConfirm_(false)
    , showImportSettings_(false)
    , showDependencies_(false)
    , showReferences_(false)
    , assetViewMode_(AssetViewMode::List)
    , gridItemSize_(64.0f)
    , useTagFilter_(false)
{
    memset(searchFilter_, 0, sizeof(searchFilter_));
    memset(renameBuffer_, 0, sizeof(renameBuffer_));
    projectRoot_ = "Assets";
    
    // Initialize tag manager
    AssetTagManager::GetInstance().Initialize(projectRoot_);
}

void ProjectPanel::Render() {
    ImGui::Begin(title_.c_str());
    
    // Search bar with advanced options
    ImGui::PushItemWidth(-1);
    bool searchChanged = ImGui::InputText("##Search", searchFilter_, sizeof(searchFilter_));
    ImGui::PopItemWidth();
    
    // Search history navigation (Up/Down arrows)
    if (searchChanged && strlen(searchFilter_) > 0) {
        // Add to history if not duplicate
        if (searchHistory_.empty() || searchHistory_.back() != std::string(searchFilter_)) {
            searchHistory_.push_back(std::string(searchFilter_));
            if (searchHistory_.size() > 20) {
                searchHistory_.erase(searchHistory_.begin());
            }
            currentSearchHistoryIndex_ = static_cast<int>(searchHistory_.size()) - 1;
        }
    }
    
    // Advanced search toggle
    ImGui::SameLine();
    if (ImGui::Button(showAdvancedSearch_ ? "▼" : "▶")) {
        showAdvancedSearch_ = !showAdvancedSearch_;
    }
    
    // Advanced search panel
    if (showAdvancedSearch_) {
        RenderAdvancedSearch();
    }
    
    // Tag filter
    RenderTagFilter();
    
    ImGui::Separator();
    
    // Two column layout
    if (viewMode_ == ViewMode::TwoColumn) {
        // Left: Folder tree
        ImGui::BeginChild("FolderTree", ImVec2(200, 0), true);
        
    if (!projectRoot_.empty() && fs::exists(projectRoot_)) {
        RenderFolderTree(projectRoot_);
    } else {
            ImGui::Text("No project root set");
            ImGui::Text("Set project root with");
            ImGui::Text("SetProjectRoot()");
        }
        
        ImGui::EndChild();
        
        ImGui::SameLine();
        
        // Right: Asset list
        ImGui::BeginChild("AssetList", ImVec2(0, 0), true);
        
        if (!selectedPath_.empty() && fs::exists(selectedPath_)) {
            RenderAssetList(selectedPath_);
        } else if (!projectRoot_.empty() && fs::exists(projectRoot_)) {
            RenderAssetList(projectRoot_);
        }
        
        ImGui::EndChild();
    } else {
        // Single column: folder tree only
        ImGui::BeginChild("FolderTree", ImVec2(0, 0), true);
        
        if (!projectRoot_.empty() && std::filesystem::exists(projectRoot_)) {
            RenderFolderTree(projectRoot_);
        }
        
        ImGui::EndChild();
    }
    
    // Context menu for empty space
    if (ImGui::BeginPopupContextWindow("ProjectContext")) {
        if (!projectRoot_.empty() && fs::exists(projectRoot_)) {
            RenderCreateMenu(projectRoot_);
        }
        ImGui::EndPopup();
    }
    
    // Render delete confirmation dialog
    RenderDeleteConfirmDialog();
    
    // Render rename dialog
    RenderRenameDialog();
    
    // View mode selector
    ImGui::Separator();
    if (ImGui::Button("List")) assetViewMode_ = AssetViewMode::List;
    ImGui::SameLine();
    if (ImGui::Button("Grid")) assetViewMode_ = AssetViewMode::Grid;
    ImGui::SameLine();
    if (ImGui::Button("Details")) assetViewMode_ = AssetViewMode::Details;
    
    // Asset info panel (bottom section)
    if (!previewFilePath_.empty()) {
        ImGui::Separator();
        RenderAssetInfo();
    }
    
    // Render dialogs
    RenderDeleteConfirmDialog();
    RenderRenameDialog();
    
    ImGui::End();
}

void ProjectPanel::SetProjectRoot(const std::string& rootPath) {
    projectRoot_ = rootPath;
    if (!projectRoot_.empty() && fs::exists(projectRoot_)) {
        selectedPath_ = projectRoot_;
    }
}

void ProjectPanel::RenderFolderTree(const fs::path& path, int depth) {
    if (!fs::exists(path) || !fs::is_directory(path)) {
        return;
    }
    
    // Indentation
    for (int i = 0; i < depth; ++i) {
        ImGui::Indent();
    }
    
    bool isExpanded = (expandedPath_ == path.string());
    bool isSelected = (selectedPath_ == path.string());
    
    // Folder icon and name
    ImGui::PushID(path.string().c_str());
    
    if (ImGui::Selectable("📁", false, 0, ImVec2(20, 0))) {
        // Toggle expansion
        if (isExpanded) {
            expandedPath_.clear();
        } else {
            expandedPath_ = path.string();
            selectedPath_ = path.string();
        }
    }
    ImGui::SameLine();
    
    if (ImGui::Selectable(path.filename().string().c_str(), isSelected)) {
        selectedPath_ = path.string();
        if (isExpanded) {
            expandedPath_.clear();
        } else {
            expandedPath_ = path.string();
        }
    }
    
    // Context menu
    if (ImGui::BeginPopupContextItem()) {
        RenderContextMenu(path, true);
        ImGui::EndPopup();
    }
    
    ImGui::PopID();
    
    // Render children if expanded
    if (isExpanded) {
        try {
            for (const auto& entry : fs::directory_iterator(path)) {
                if (entry.is_directory()) {
                    RenderFolderTree(entry.path(), depth + 1);
                }
            }
        } catch (const std::exception& e) {
            // Ignore permission errors
        }
    }
    
    // Unindent
    for (int i = 0; i < depth; ++i) {
        ImGui::Unindent();
    }
}

void ProjectPanel::RenderAssetList(const fs::path& path) {
    if (!fs::exists(path) || !fs::is_directory(path)) {
        return;
    }
    
    try {
        std::vector<fs::path> files;
        std::vector<fs::path> dirs;
        
        for (const auto& entry : fs::directory_iterator(path)) {
            if (MatchesFilter(entry.path()) && MatchesAdvancedSearch(entry.path())) {
                if (entry.is_directory()) {
                    dirs.push_back(entry.path());
                } else {
                    files.push_back(entry.path());
                }
            }
        }
        
        // Sort
        std::sort(dirs.begin(), dirs.end());
        std::sort(files.begin(), files.end());
        
        // Render directories first
        for (const auto& dir : dirs) {
            ImGui::PushID(dir.string().c_str());
            
            if (ImGui::Selectable("📁", false, 0, ImVec2(20, 0))) {
                selectedPath_ = dir.string();
            }
            ImGui::SameLine();
            
            if (ImGui::Selectable(dir.filename().string().c_str(), false)) {
                selectedPath_ = dir.string();
            }
            
            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                RenderContextMenu(dir, true);
                ImGui::EndPopup();
            }
            
            ImGui::PopID();
        }
        
        // Render files based on view mode (with tag filtering)
        for (const auto& file : files) {
            // Apply tag filter
            if (useTagFilter_ && !MatchesTagFilter(file)) {
                continue;
            }
            
            ImGui::PushID(file.string().c_str());
            
            std::string filePath = file.string();
            bool isSelected = (previewFilePath_ == filePath);
            
            switch (assetViewMode_) {
                case AssetViewMode::List:
                    RenderAssetListItem(file);
                    break;
                case AssetViewMode::Grid:
                    RenderAssetGridItem(file);
                    break;
                case AssetViewMode::Details:
                    RenderAssetDetailsItem(file);
                    break;
            }
            
            // Handle selection
            if (ImGui::IsItemClicked()) {
                previewFilePath_ = filePath;
                infoAssetPath_ = filePath;
            }
            
            // Drag and drop for all assets
            if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
                ImGui::SetDragDropPayload("ASSET_PATH", filePath.c_str(), filePath.length() + 1);
                ImGui::Text("Drag %s", file.filename().string().c_str());
                ImGui::EndDragDropSource();
            }
            
            // Context menu
            if (ImGui::BeginPopupContextItem()) {
                RenderContextMenu(file, false);
                ImGui::EndPopup();
            }
            
            ImGui::PopID();
        }
    } catch (const std::exception& e) {
        ImGui::Text("Error reading directory: %s", e.what());
    }
}

void ProjectPanel::RenderAssetListItem(const fs::path& filePath) {
    std::string ext = filePath.extension().string();
    void* iconTextureID = GetFileIconTextureID(ext);
    
    // Render icon
    if (iconTextureID) {
        ImGui::Image(iconTextureID, ImVec2(16, 16));
    } else {
        const char* icon = GetFileIcon(ext);
        if (icon) {
            ImGui::Text("%s", icon);
        }
    }
    ImGui::SameLine();
    
    bool isSelected = (previewFilePath_ == filePath.string());
    if (ImGui::Selectable(filePath.filename().string().c_str(), isSelected)) {
        previewFilePath_ = filePath.string();
        infoAssetPath_ = filePath.string();
    }
}

void ProjectPanel::RenderAssetGridItem(const fs::path& filePath) {
    std::string ext = filePath.extension().string();
    void* iconTextureID = GetFileIconTextureID(ext);
    
    ImVec2 itemSize(gridItemSize_, gridItemSize_);
    ImVec2 cursorPos = ImGui::GetCursorPos();
    ImVec2 windowPos = ImGui::GetWindowPos();
    ImVec2 mousePos = ImGui::GetMousePos();
    
    // Calculate if mouse is over this item
    bool isHovered = (mousePos.x >= windowPos.x + cursorPos.x && 
                     mousePos.x < windowPos.x + cursorPos.x + itemSize.x &&
                     mousePos.y >= windowPos.y + cursorPos.y && 
                     mousePos.y < windowPos.y + cursorPos.y + itemSize.y);
    
    bool isSelected = (previewFilePath_ == filePath.string());
    
    // Draw background
    ImU32 bgColor = isSelected ? ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 0.5f, 0.8f, 0.5f)) :
                   isHovered ? ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 0.3f, 0.3f, 0.5f)) :
                   ImGui::ColorConvertFloat4ToU32(ImVec4(0.2f, 0.2f, 0.2f, 0.3f));
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(
        ImVec2(windowPos.x + cursorPos.x, windowPos.y + cursorPos.y),
        ImVec2(windowPos.x + cursorPos.x + itemSize.x, windowPos.y + cursorPos.y + itemSize.y),
        bgColor
    );
    
    // Center icon
    float iconSize = gridItemSize_ * 0.6f;
    float iconX = cursorPos.x + (gridItemSize_ - iconSize) * 0.5f;
    float iconY = cursorPos.y + (gridItemSize_ - iconSize) * 0.3f;
    
    ImGui::SetCursorPos(ImVec2(iconX, iconY));
    if (iconTextureID) {
        ImGui::Image(iconTextureID, ImVec2(iconSize, iconSize));
    }
    
    // Render tags (small badges at top)
    auto& tagManager = AssetTagManager::GetInstance();
    auto guid = Asset::AssetDatabase::GetInstance().GetGUIDFromPath(filePath.string());
    if (guid.IsValid()) {
        auto tags = tagManager.GetTags(guid);
        if (!tags.empty()) {
            ImGui::SetCursorPos(ImVec2(cursorPos.x + 2, cursorPos.y + 2));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(1, 0));
            int tagCount = 0;
            for (const auto& tag : tags) {
                if (tagCount >= 3) break; // Limit to 3 tags in grid view
                ImU32 color = tagManager.GetTagColor(tag);
                ImGui::PushStyleColor(ImGuiCol_Button, color);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
                ImGui::SmallButton(tag.substr(0, 2).c_str()); // Show first 2 chars
                ImGui::PopStyleColor(3);
                ImGui::SameLine();
                tagCount++;
            }
            ImGui::PopStyleVar();
        }
    }
    
    // File name below icon
    std::string filename = filePath.filename().string();
    ImVec2 textSize = ImGui::CalcTextSize(filename.c_str());
    float textX = cursorPos.x + (gridItemSize_ - textSize.x) * 0.5f;
    float textY = cursorPos.y + gridItemSize_ - textSize.y - 5.0f;
    
    ImGui::SetCursorPos(ImVec2(textX, textY));
    ImGui::Text("%s", filename.c_str());
    
    // Make entire area selectable
    ImGui::SetCursorPos(cursorPos);
    if (ImGui::InvisibleButton(filePath.string().c_str(), itemSize)) {
        previewFilePath_ = filePath.string();
        infoAssetPath_ = filePath.string();
    }
    
    // Wrap to next line
    float nextX = cursorPos.x + gridItemSize_ + 5.0f;
    if (nextX + gridItemSize_ > ImGui::GetContentRegionAvail().x) {
        ImGui::SetCursorPos(ImVec2(0, cursorPos.y + gridItemSize_ + 5.0f));
    } else {
        ImGui::SameLine();
    }
}

void ProjectPanel::RenderAssetDetailsItem(const fs::path& filePath) {
    std::string ext = filePath.extension().string();
    void* iconTextureID = GetFileIconTextureID(ext);
    
    // Icon
    if (iconTextureID) {
        ImGui::Image(iconTextureID, ImVec2(16, 16));
    }
    ImGui::SameLine();
    
    // Name
    bool isSelected = (previewFilePath_ == filePath.string());
    if (ImGui::Selectable(filePath.filename().string().c_str(), isSelected)) {
        previewFilePath_ = filePath.string();
        infoAssetPath_ = filePath.string();
    }
    
    // File size
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);
    try {
        if (fs::exists(filePath)) {
            auto fileSize = fs::file_size(filePath);
            std::string sizeStr;
            if (fileSize < 1024) {
                sizeStr = std::to_string(fileSize) + " B";
            } else if (fileSize < 1024 * 1024) {
                sizeStr = std::to_string(fileSize / 1024) + " KB";
            } else {
                sizeStr = std::to_string(fileSize / (1024 * 1024)) + " MB";
            }
            ImGui::Text("%s", sizeStr.c_str());
        }
    } catch (...) {
        ImGui::Text("-");
    }
}

const char* ProjectPanel::GetFileIcon(const std::string& extension) const {
    return nullptr;
}

void* ProjectPanel::GetFileIconTextureID(const std::string& extension) const {
    auto& iconManager = IconManager::GetInstance();
    return iconManager.GetImGuiTextureIDForExtension(extension);
}

bool ProjectPanel::MatchesFilter(const fs::path& path) const {
    if (strlen(searchFilter_) == 0) {
        return true;
    }
    
    std::string filename = path.filename().string();
    std::transform(filename.begin(), filename.end(), filename.begin(), ::tolower);
    
    std::string filter = searchFilter_;
    std::transform(filter.begin(), filter.end(), filter.begin(), ::tolower);
    
    return filename.find(filter) != std::string::npos;
}

void ProjectPanel::RenderContextMenu(const fs::path& path, bool isDirectory) {
    if (ImGui::MenuItem("Show in Explorer")) {
        #ifdef _WIN32
            std::string command = "explorer /select,\"" + path.string() + "\"";
            if (isDirectory) {
                command = "explorer \"" + path.string() + "\"";
            }
            system(command.c_str());
        #elif defined(__linux__)
            std::string command = "xdg-open \"" + path.string() + "\"";
            system(command.c_str());
        #elif defined(__APPLE__)
            std::string command = "open \"" + path.string() + "\"";
            system(command.c_str());
        #endif
        Core::Log::InfoFmt("Show in Explorer: %s", path.string().c_str());
    }
    
    if (!isDirectory) {
        ImGui::Separator();
        if (ImGui::MenuItem("Import Settings")) {
            infoAssetPath_ = path.string();
            showImportSettings_ = true;
        }
        if (ImGui::MenuItem("Dependencies")) {
            infoAssetPath_ = path.string();
            showDependencies_ = true;
        }
        if (ImGui::MenuItem("References")) {
            infoAssetPath_ = path.string();
            showReferences_ = true;
        }
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Create")) {
        ImGui::OpenPopup("CreateMenu");
    }
    
    if (ImGui::BeginPopup("CreateMenu")) {
        RenderCreateMenu(isDirectory ? path : path.parent_path());
        ImGui::EndPopup();
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Delete")) {
        HandleDelete(path);
    }
    
    if (ImGui::MenuItem("Rename")) {
        HandleRename(path);
    }
}

void ProjectPanel::RenderCreateMenu(const fs::path& parentPath) {
    if (ImGui::MenuItem("Folder")) {
        std::string newFolderName = "New Folder";
        fs::path newFolderPath = parentPath / newFolderName;
        
        int counter = 1;
        while (FileOperations::DirectoryExists(newFolderPath.string())) {
            newFolderName = "New Folder (" + std::to_string(counter) + ")";
            newFolderPath = parentPath / newFolderName;
            counter++;
        }
        
        if (FileOperations::CreateDirectory(newFolderPath.string())) {
            Core::Log::InfoFmt("Created folder: %s", newFolderPath.string().c_str());
            selectedPath_ = parentPath.string();
            expandedPath_ = parentPath.string();
        } else {
            Core::Log::ErrorFmt("Failed to create folder: %s", newFolderPath.string().c_str());
        }
    }
    
    if (ImGui::MenuItem("C# Script")) {
        std::string scriptName = "NewBehaviourScript";
        fs::path scriptPath = parentPath / (scriptName + ".cs");
        
        int counter = 1;
        while (FileOperations::FileExists(scriptPath.string())) {
            scriptName = "NewBehaviourScript" + std::to_string(counter);
            scriptPath = parentPath / (scriptName + ".cs");
            counter++;
        }
        
        std::string scriptContent = 
            "using Engine;\n"
            "\n"
            "public class " + scriptName + " : MonoBehaviour\n"
            "{\n"
            "    protected override void Start()\n"
            "    {\n"
            "        \n"
            "    }\n"
            "\n"
            "    protected override void Update()\n"
            "    {\n"
            "        \n"
            "    }\n"
            "}\n";
        
        if (FileOperations::CreateFile(scriptPath.string(), scriptContent)) {
            Core::Log::InfoFmt("Created C# script: %s", scriptPath.string().c_str());
            selectedPath_ = parentPath.string();
            previewFilePath_ = scriptPath.string();
            infoAssetPath_ = scriptPath.string();
        } else {
            Core::Log::ErrorFmt("Failed to create C# script: %s", scriptPath.string().c_str());
        }
    }
    
    if (ImGui::MenuItem("Material")) {
        std::string materialName = "New Material";
        fs::path materialPath = parentPath / (materialName + ".mat");
        
        int counter = 1;
        while (FileOperations::FileExists(materialPath.string())) {
            materialName = "New Material (" + std::to_string(counter) + ")";
            materialPath = parentPath / (materialName + ".mat");
            counter++;
        }
        
        std::string materialContent = 
            "{\n"
            "    \"name\": \"" + materialName + "\",\n"
            "    \"shader\": \"\",\n"
            "    \"properties\": {}\n"
            "}\n";
        
        if (FileOperations::CreateFile(materialPath.string(), materialContent)) {
            Core::Log::InfoFmt("Created material: %s", materialPath.string().c_str());
            selectedPath_ = parentPath.string();
            previewFilePath_ = materialPath.string();
            infoAssetPath_ = materialPath.string();
        } else {
            Core::Log::ErrorFmt("Failed to create material: %s", materialPath.string().c_str());
        }
    }
    
    if (ImGui::MenuItem("Prefab")) {
        auto selectedId = SelectionManager::GetInstance().GetSelected();
        if (selectedId != 0) {
            auto* gameObject = reinterpret_cast<Core::GameObject*>(selectedId);
            if (gameObject) {
                std::string prefabName = gameObject->GetName() + ".prefab";
                fs::path prefabPath = parentPath / prefabName;
                
                auto prefab = Asset::PrefabManager::GetInstance().CreatePrefab(
                    gameObject, prefabPath.string());
                
                if (prefab) {
                    Core::Log::InfoFmt("Created prefab: %s", prefabPath.string().c_str());
                    previewFilePath_ = prefabPath.string();
                    infoAssetPath_ = prefabPath.string();
                }
            }
        }
    }
}

void ProjectPanel::RenderAssetPreview(const fs::path& filePath) {
    if (!assetPreview_) {
        return;
    }
    
    ImVec2 previewSize = AssetPreview::GetPreviewSize(filePath.string());
    previewSize.x = ImGui::GetContentRegionAvail().x;
    
    assetPreview_->RenderAssetPreview(filePath.string(), previewSize);
}

void ProjectPanel::HandleDelete(const fs::path& path) {
    deletePath_ = path.string();
    showDeleteConfirm_ = true;
}

void ProjectPanel::HandleRename(const fs::path& path) {
    renamePath_ = path.string();
    std::string filename = path.filename().string();
    strncpy(renameBuffer_, filename.c_str(), sizeof(renameBuffer_) - 1);
    renameBuffer_[sizeof(renameBuffer_) - 1] = '\0';
    isRenaming_ = true;
}

void ProjectPanel::RenderDeleteConfirmDialog() {
    if (!showDeleteConfirm_) {
        return;
    }
    
    ImGui::OpenPopup("Delete Confirm");
    
    if (ImGui::BeginPopupModal("Delete Confirm", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        fs::path path(deletePath_);
        bool isDirectory = fs::is_directory(path);
        
        ImGui::Text("Are you sure you want to delete:");
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "%s", path.filename().string().c_str());
        ImGui::Text("%s", isDirectory ? "(Folder and all contents)" : "(File)");
        
        ImGui::Separator();
        
        if (ImGui::Button("Delete", ImVec2(120, 0))) {
            bool success = false;
            if (isDirectory) {
                success = FileOperations::DeleteDirectory(deletePath_);
            } else {
                success = FileOperations::DeleteFile(deletePath_);
            }
            
            if (success) {
                Core::Log::InfoFmt("Deleted: %s", deletePath_.c_str());
                if (previewFilePath_ == deletePath_) {
                    previewFilePath_.clear();
                    infoAssetPath_.clear();
                }
                fs::path parentPath = fs::path(deletePath_).parent_path();
                selectedPath_ = parentPath.string();
            } else {
                Core::Log::ErrorFmt("Failed to delete: %s", deletePath_.c_str());
            }
            
            showDeleteConfirm_ = false;
            deletePath_.clear();
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            showDeleteConfirm_ = false;
            deletePath_.clear();
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
}

void ProjectPanel::RenderRenameDialog() {
    if (!isRenaming_ || renamePath_.empty()) {
        return;
    }
    
    ImGui::OpenPopup("Rename");
    
    if (ImGui::BeginPopupModal("Rename", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        fs::path oldPath(renamePath_);
        fs::path parentPath = oldPath.parent_path();
        
        ImGui::Text("Rename:");
        ImGui::Text("%s", oldPath.filename().string().c_str());
        
        ImGui::Separator();
        
        ImGui::InputText("##NewName", renameBuffer_, sizeof(renameBuffer_));
        
        ImGui::Separator();
        
        if (ImGui::Button("OK", ImVec2(120, 0))) {
            std::string newName(renameBuffer_);
            if (!newName.empty() && newName != oldPath.filename().string()) {
                fs::path newPath = parentPath / newName;
                
                if (FileOperations::Rename(renamePath_, newPath.string())) {
                    Core::Log::InfoFmt("Renamed: %s -> %s", renamePath_.c_str(), newPath.string().c_str());
                    if (previewFilePath_ == renamePath_) {
                        previewFilePath_ = newPath.string();
                        infoAssetPath_ = newPath.string();
                    }
                    selectedPath_ = newPath.string();
                } else {
                    Core::Log::ErrorFmt("Failed to rename: %s", renamePath_.c_str());
                }
            }
            
            isRenaming_ = false;
            renamePath_.clear();
            memset(renameBuffer_, 0, sizeof(renameBuffer_));
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            isRenaming_ = false;
            renamePath_.clear();
            memset(renameBuffer_, 0, sizeof(renameBuffer_));
            ImGui::CloseCurrentPopup();
        }
        
        if (ImGui::IsWindowAppearing()) {
            ImGui::SetKeyboardFocusHere();
        }
        
        ImGui::EndPopup();
    }
}

void ProjectPanel::RenderAssetInfo() {
    if (infoAssetPath_.empty()) {
        return;
    }
    
    fs::path assetPath(infoAssetPath_);
    
    // Tabs for different info views
    if (ImGui::BeginTabBar("AssetInfoTabs")) {
        // Preview tab
        if (ImGui::BeginTabItem("Preview")) {
            if (AssetPreview::SupportsPreview(infoAssetPath_)) {
                RenderAssetPreview(assetPath);
            } else {
                ImGui::Text("No preview available for this asset type");
            }
            ImGui::EndTabItem();
        }
        
        // Tags tab
        if (ImGui::BeginTabItem("Tags")) {
            RenderTagEditor(assetPath);
            ImGui::EndTabItem();
        }
        
        // Import Settings tab
        if (ImGui::BeginTabItem("Import Settings")) {
            RenderImportSettings(assetPath);
            ImGui::EndTabItem();
        }
        
        // Dependencies tab
        if (ImGui::BeginTabItem("Dependencies")) {
            RenderDependencies(assetPath);
            ImGui::EndTabItem();
        }
        
        // References tab
        if (ImGui::BeginTabItem("References")) {
            RenderReferences(assetPath);
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
}

void ProjectPanel::RenderImportSettings(const fs::path& filePath) {
    std::string ext = filePath.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    // File info
    ImGui::Text("File Path: %s", filePath.string().c_str());
    
    try {
        if (fs::exists(filePath)) {
            auto fileSize = fs::file_size(filePath);
            double sizeMB = static_cast<double>(fileSize) / (1024.0 * 1024.0);
            ImGui::Text("File Size: %.2f MB (%llu bytes)", sizeMB, static_cast<unsigned long long>(fileSize));
            
            auto writeTime = fs::last_write_time(filePath);
            auto timeT = std::chrono::system_clock::to_time_t(
                std::chrono::file_clock::to_sys(writeTime));
            char timeStr[64];
            std::strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", std::localtime(&timeT));
            ImGui::Text("Last Modified: %s", timeStr);
        }
    } catch (...) {
        ImGui::Text("Unable to read file info");
    }
    
    ImGui::Separator();
    
    // Type-specific import settings
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".bmp" || ext == ".dds" || ext == ".ktx" || ext == ".hdr") {
        RenderTextureImportSettings(filePath);
    } else if (ext == ".obj" || ext == ".fbx" || ext == ".gltf" || ext == ".glb" || ext == ".dae") {
        RenderMeshImportSettings(filePath);
    } else if (ext == ".wav" || ext == ".ogg" || ext == ".mp3" || ext == ".aiff" || ext == ".aif") {
        RenderAudioImportSettings(filePath);
    } else {
        ImGui::Text("No import settings available for this file type");
    }
}

void ProjectPanel::RenderTextureImportSettings(const fs::path& filePath) {
    ImGui::Text("Texture Import Settings");
    ImGui::Separator();
    
    // Load existing settings or use defaults
    static std::unordered_map<std::string, Asset::TextureAsset::ImportSettings> textureSettings;
    std::string fileKey = filePath.string();
    
    if (textureSettings.find(fileKey) == textureSettings.end()) {
        // Try to load from meta file
        fs::path metaPath = GetMetaFilePath(filePath);
        if (fs::exists(metaPath)) {
            std::string settingsJson;
            if (LoadImportSettings(filePath, settingsJson)) {
                // TODO: Parse JSON and load settings
            }
        }
        
        // Initialize with defaults
        textureSettings[fileKey] = Asset::TextureAsset::ImportSettings();
        
        // Try to get existing texture asset settings
        auto guid = Asset::AssetDatabase::GetInstance().GetGUIDFromPath(filePath.string());
        if (guid.IsValid()) {
            auto texture = Asset::TextureManager::GetInstance().GetTexture(guid);
            if (texture) {
                textureSettings[fileKey] = texture->GetImportSettings();
            }
        }
    }
    
    auto& settings = textureSettings[fileKey];
    
    // Texture Type (read-only for now)
    ImGui::Text("Texture Type: 2D");
    
    // sRGB Color Space
    bool sRGB = settings.sRGB;
    if (ImGui::Checkbox("sRGB (Color Texture)", &sRGB)) {
        settings.sRGB = sRGB;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Enable for color textures, disable for data textures");
        ImGui::EndTooltip();
    }
    
    // Alpha Source
    ImGui::Text("Alpha Source: From Input");
    
    // Non-Power of 2
    ImGui::Text("Non-Power of 2: None");
    
    // Read/Write Enabled
    static bool readWriteEnabled = false;
    ImGui::Checkbox("Read/Write Enabled", &readWriteEnabled);
    
    ImGui::Separator();
    ImGui::Text("Default");
    
    // Filter Mode
    const char* filterModes[] = { "Point (no filter)", "Bilinear", "Trilinear" };
    int filterModeIndex = static_cast<int>(settings.filterMode);
    if (ImGui::Combo("Filter Mode", &filterModeIndex, filterModes, IM_ARRAYSIZE(filterModes))) {
        settings.filterMode = static_cast<Asset::TextureFilterMode>(filterModeIndex);
    }
    
    // Wrap Mode
    const char* wrapModes[] = { "Repeat", "Clamp", "Mirror", "Mirror Once" };
    int wrapModeUIndex = static_cast<int>(settings.wrapModeU);
    int wrapModeVIndex = static_cast<int>(settings.wrapModeV);
    
    if (ImGui::Combo("Wrap Mode U", &wrapModeUIndex, wrapModes, IM_ARRAYSIZE(wrapModes))) {
        settings.wrapModeU = static_cast<Asset::TextureWrapMode>(wrapModeUIndex);
    }
    if (ImGui::Combo("Wrap Mode V", &wrapModeVIndex, wrapModes, IM_ARRAYSIZE(wrapModes))) {
        settings.wrapModeV = static_cast<Asset::TextureWrapMode>(wrapModeVIndex);
    }
    
    ImGui::Separator();
    ImGui::Text("Advanced");
    
    // Generate Mip Maps
    bool generateMipmaps = settings.generateMipmaps;
    if (ImGui::Checkbox("Generate Mip Maps", &generateMipmaps)) {
        settings.generateMipmaps = generateMipmaps;
    }
    
    // Max Size
    const int maxSizeOptions[] = { 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192 };
    int currentMaxSize = 2048; // Default
    int maxSizeIndex = 6; // Default to 2048
    for (int i = 0; i < IM_ARRAYSIZE(maxSizeOptions); ++i) {
        if (maxSizeOptions[i] == currentMaxSize) {
            maxSizeIndex = i;
            break;
        }
    }
    const char* maxSizeLabels[] = { "32", "64", "128", "256", "512", "1024", "2048", "4096", "8192" };
    if (ImGui::Combo("Max Size", &maxSizeIndex, maxSizeLabels, IM_ARRAYSIZE(maxSizeLabels))) {
        currentMaxSize = maxSizeOptions[maxSizeIndex];
    }
    
    // Compression
    const char* compressionOptions[] = { "None", "Low", "Normal", "High" };
    int compressionIndex = static_cast<int>(settings.compressionQuality);
    if (ImGui::Combo("Compression", &compressionIndex, compressionOptions, IM_ARRAYSIZE(compressionOptions))) {
        settings.compressionQuality = static_cast<Asset::CompressionQuality>(compressionIndex);
    }
    
    // Format
    const char* formatOptions[] = { 
        "RGBA 32 bit", "RGB 24 bit", "Alpha 8 bit", "RGB Compressed DXT1", 
        "RGBA Compressed DXT5", "RGB Compressed BC6H", "RGBA Compressed BC7"
    };
    int formatIndex = 0; // Map from Renderer::TextureFormat
    if (ImGui::Combo("Format", &formatIndex, formatOptions, IM_ARRAYSIZE(formatOptions))) {
        // Map back to Renderer::TextureFormat
        switch (formatIndex) {
            case 0: settings.format = Renderer::TextureFormat::RGBA8_UNORM; break;
            case 1: settings.format = Renderer::TextureFormat::RGB8_UNORM; break;
            case 2: settings.format = Renderer::TextureFormat::R8_UNORM; break;
            // Add more format mappings as needed
            default: settings.format = Renderer::TextureFormat::RGBA8_UNORM; break;
        }
    }
    
    ImGui::Separator();
    
    // Platform-specific settings (collapsible)
    if (ImGui::CollapsingHeader("Platform-specific")) {
        ImGui::Text("Default");
        ImGui::Indent();
        ImGui::Text("Max Size: %d", currentMaxSize);
        ImGui::Text("Compression: %s", compressionOptions[compressionIndex]);
        ImGui::Unindent();
        
        // Add more platforms as needed (Android, iOS, etc.)
    }
    
    ImGui::Separator();
    
    // Apply and Reimport buttons
    if (ImGui::Button("Apply", ImVec2(100, 0))) {
        // Serialize settings to JSON
        Serialization::JSONSerializer serializer;
        serializer.BeginObject("TextureImportSettings");
        serializer.WriteBool("sRGB", settings.sRGB);
        serializer.WriteInt("filterMode", static_cast<int>(settings.filterMode));
        serializer.WriteInt("wrapModeU", static_cast<int>(settings.wrapModeU));
        serializer.WriteInt("wrapModeV", static_cast<int>(settings.wrapModeV));
        serializer.WriteBool("generateMipmaps", settings.generateMipmaps);
        serializer.WriteInt("compressionQuality", static_cast<int>(settings.compressionQuality));
        serializer.WriteInt("format", static_cast<int>(settings.format));
        serializer.EndObject();
        
        std::string settingsJson = serializer.GetJSONString();
        if (SaveImportSettings(filePath, settingsJson)) {
            Core::Log::InfoFmt("Applied texture import settings for: %s", filePath.string().c_str());
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Revert", ImVec2(100, 0))) {
        // Reload settings from meta file
        textureSettings.erase(fileKey);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reimport", ImVec2(100, 0))) {
        // Reimport texture with new settings
        auto guid = Asset::AssetDatabase::GetInstance().GetGUIDFromPath(filePath.string());
        if (guid.IsValid()) {
            Asset::TextureManager::GetInstance().UnloadTexture(guid);
            auto texture = Asset::TextureManager::GetInstance().LoadTexture(filePath.string(), settings);
            if (texture) {
                Core::Log::InfoFmt("Reimported texture: %s", filePath.string().c_str());
            }
        }
    }
}

void ProjectPanel::RenderMeshImportSettings(const fs::path& filePath) {
    ImGui::Text("Model Import Settings");
    ImGui::Separator();
    
    // Mesh settings
    static std::unordered_map<std::string, struct MeshImportSettings> meshSettings;
    std::string fileKey = filePath.string();
    
    struct MeshImportSettings {
        float scaleFactor = 1.0f;
        bool importNormals = true;
        bool importTangents = true;
        bool importUVs = true;
        bool optimizeMesh = false;
        bool generateColliders = false;
        bool importMaterials = true;
        bool importAnimations = true;
        bool importBlendShapes = false;
        bool swapYZ = false;
    };
    
    if (meshSettings.find(fileKey) == meshSettings.end()) {
        // Try to load from meta file
        fs::path metaPath = GetMetaFilePath(filePath);
        if (fs::exists(metaPath)) {
            std::string settingsJson;
            if (LoadImportSettings(filePath, settingsJson)) {
                // Parse JSON and load settings
                Serialization::JSONDeserializer deserializer(settingsJson);
                if (deserializer.BeginObject("MeshImportSettings")) {
                    MeshImportSettings loaded;
                    deserializer.ReadFloat("scaleFactor", loaded.scaleFactor);
                    deserializer.ReadBool("importNormals", loaded.importNormals);
                    deserializer.ReadBool("importTangents", loaded.importTangents);
                    deserializer.ReadBool("optimizeMesh", loaded.optimizeMesh);
                    deserializer.ReadBool("generateColliders", loaded.generateColliders);
                    deserializer.ReadBool("importMaterials", loaded.importMaterials);
                    deserializer.ReadBool("importAnimations", loaded.importAnimations);
                    meshSettings[fileKey] = loaded;
                    deserializer.EndObject();
                } else {
                    meshSettings[fileKey] = MeshImportSettings();
                }
            } else {
                meshSettings[fileKey] = MeshImportSettings();
            }
        } else {
            meshSettings[fileKey] = MeshImportSettings();
        }
    }
    
    auto& settings = meshSettings[fileKey];
    
    // Scale Factor
    if (ImGui::DragFloat("Scale Factor", &settings.scaleFactor, 0.01f, 0.01f, 100.0f)) {
        // Settings changed
    }
    
    // Mesh Compression
    const char* compressionOptions[] = { "Off", "Low", "Medium", "High" };
    static int meshCompression = 0;
    ImGui::Combo("Mesh Compression", &meshCompression, compressionOptions, IM_ARRAYSIZE(compressionOptions));
    
    // Read/Write Enabled
    static bool meshReadWrite = false;
    ImGui::Checkbox("Read/Write Enabled", &meshReadWrite);
    
    ImGui::Separator();
    ImGui::Text("Normals & Tangents");
    
    // Import Normals
    if (ImGui::Checkbox("Import Normals", &settings.importNormals)) {
        // Settings changed
    }
    
    // Calculate Normals
    static bool calculateNormals = false;
    ImGui::Checkbox("Calculate Normals", &calculateNormals);
    
    // Smoothing Angle
    static float smoothingAngle = 60.0f;
    ImGui::DragFloat("Smoothing Angle", &smoothingAngle, 1.0f, 0.0f, 180.0f);
    
    // Import Tangents
    if (ImGui::Checkbox("Import Tangents", &settings.importTangents)) {
        // Settings changed
    }
    
    // Calculate Tangents
    static bool calculateTangents = false;
    ImGui::Checkbox("Calculate Tangents", &calculateTangents);
    
    ImGui::Separator();
    ImGui::Text("Geometry");
    
    // Keep Quads
    static bool keepQuads = false;
    ImGui::Checkbox("Keep Quads", &keepQuads);
    
    // Weld Vertices
    static bool weldVertices = true;
    ImGui::Checkbox("Weld Vertices", &weldVertices);
    
    // Optimize Mesh
    if (ImGui::Checkbox("Optimize Mesh", &settings.optimizeMesh)) {
        // Settings changed
    }
    
    // Generate Colliders
    if (ImGui::Checkbox("Generate Colliders", &settings.generateColliders)) {
        // Settings changed
    }
    
    ImGui::Separator();
    ImGui::Text("Materials");
    
    // Import Materials
    if (ImGui::Checkbox("Import Materials", &settings.importMaterials)) {
        // Settings changed
    }
    
    // Material Naming
    const char* materialNamingOptions[] = { "By Base Texture Name", "By Material Name", "Model Name + Material Name" };
    static int materialNaming = 0;
    ImGui::Combo("Material Naming", &materialNaming, materialNamingOptions, IM_ARRAYSIZE(materialNamingOptions));
    
    // Material Search
    const char* materialSearchOptions[] = { "Local Material Folder", "Recursive-Up", "Everywhere" };
    static int materialSearch = 0;
    ImGui::Combo("Material Search", &materialSearch, materialSearchOptions, IM_ARRAYSIZE(materialSearchOptions));
    
    ImGui::Separator();
    ImGui::Text("Animation");
    
    // Import Animation
    if (ImGui::Checkbox("Import Animation", &settings.importAnimations)) {
        // Settings changed
    }
    
    // Animations (if available)
    ImGui::Text("Animations: (None)");
    
    ImGui::Separator();
    
    // Apply and Reimport buttons
    if (ImGui::Button("Apply", ImVec2(100, 0))) {
        // Serialize settings to JSON
        Serialization::JSONSerializer serializer;
        serializer.BeginObject("MeshImportSettings");
        serializer.WriteFloat("scaleFactor", settings.scaleFactor);
        serializer.WriteBool("importNormals", settings.importNormals);
        serializer.WriteBool("importTangents", settings.importTangents);
        serializer.WriteBool("optimizeMesh", settings.optimizeMesh);
        serializer.WriteBool("generateColliders", settings.generateColliders);
        serializer.WriteBool("importMaterials", settings.importMaterials);
        serializer.WriteBool("importAnimations", settings.importAnimations);
        serializer.EndObject();
        
        std::string settingsJson = serializer.GetJSONString();
        if (SaveImportSettings(filePath, settingsJson)) {
            Core::Log::InfoFmt("Applied mesh import settings for: %s", filePath.string().c_str());
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Revert", ImVec2(100, 0))) {
        meshSettings.erase(fileKey);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reimport", ImVec2(100, 0))) {
        // Reimport mesh using EditorUtility
        if (EditorUtility::ReimportAsset(filePath.string())) {
            Core::Log::InfoFmt("Reimported mesh: %s", filePath.string().c_str());
        } else {
            Core::Log::ErrorFmt("Failed to reimport mesh: %s", filePath.string().c_str());
        }
    }
}

void ProjectPanel::RenderAudioImportSettings(const fs::path& filePath) {
    ImGui::Text("Audio Import Settings");
    ImGui::Separator();
    
    // Audio settings
    static std::unordered_map<std::string, struct AudioImportSettings> audioSettings;
    std::string fileKey = filePath.string();
    
    struct AudioImportSettings {
        bool forceToMono = false;
        bool loadInBackground = false;
        bool ambisonic = false;
        bool preloadAudioData = true;
        bool loadType = true; // true = Decompress On Load, false = Compressed In Memory
        int compressionFormat = 0; // 0 = PCM, 1 = Vorbis, 2 = ADPCM
        int quality = 100; // 0-100
        int sampleRateSetting = 0; // 0 = Preserve Sample Rate, 1 = Optimize Sample Rate
    };
    
    if (audioSettings.find(fileKey) == audioSettings.end()) {
        // Try to load from meta file
        fs::path metaPath = GetMetaFilePath(filePath);
        if (fs::exists(metaPath)) {
            std::string settingsJson;
            if (LoadImportSettings(filePath, settingsJson)) {
                // Parse JSON and load settings
                Serialization::JSONDeserializer deserializer(settingsJson);
                if (deserializer.BeginObject("AudioImportSettings")) {
                    AudioImportSettings loaded;
                    deserializer.ReadBool("forceToMono", loaded.forceToMono);
                    deserializer.ReadBool("loadInBackground", loaded.loadInBackground);
                    deserializer.ReadBool("ambisonic", loaded.ambisonic);
                    deserializer.ReadInt("loadType", reinterpret_cast<int&>(loaded.loadType));
                    deserializer.ReadBool("preloadAudioData", loaded.preloadAudioData);
                    deserializer.ReadInt("compressionFormat", reinterpret_cast<int&>(loaded.compressionFormat));
                    deserializer.ReadFloat("quality", loaded.quality);
                    deserializer.ReadInt("sampleRateSetting", reinterpret_cast<int&>(loaded.sampleRateSetting));
                    deserializer.ReadInt("sampleRateOverride", loaded.sampleRateOverride);
                    audioSettings[fileKey] = loaded;
                    deserializer.EndObject();
                } else {
                    audioSettings[fileKey] = AudioImportSettings();
                }
            } else {
                audioSettings[fileKey] = AudioImportSettings();
            }
        } else {
            audioSettings[fileKey] = AudioImportSettings();
        }
    }
    
    auto& settings = audioSettings[fileKey];
    
    // Force To Mono
    if (ImGui::Checkbox("Force To Mono", &settings.forceToMono)) {
        // Settings changed
    }
    
    // Load In Background
    if (ImGui::Checkbox("Load In Background", &settings.loadInBackground)) {
        // Settings changed
    }
    
    // Ambisonic
    if (ImGui::Checkbox("Ambisonic", &settings.ambisonic)) {
        // Settings changed
    }
    
    ImGui::Separator();
    ImGui::Text("Default");
    
    // Load Type
    const char* loadTypeOptions[] = { "Decompress On Load", "Compressed In Memory", "Streaming" };
    int loadTypeIndex = settings.loadType ? 0 : 1;
    if (ImGui::Combo("Load Type", &loadTypeIndex, loadTypeOptions, IM_ARRAYSIZE(loadTypeOptions))) {
        settings.loadType = (loadTypeIndex == 0);
    }
    
    // Preload Audio Data
    if (ImGui::Checkbox("Preload Audio Data", &settings.preloadAudioData)) {
        // Settings changed
    }
    
    // Compression Format
    const char* compressionFormats[] = { "PCM", "Vorbis", "ADPCM" };
    if (ImGui::Combo("Compression Format", &settings.compressionFormat, compressionFormats, IM_ARRAYSIZE(compressionFormats))) {
        // Settings changed
    }
    
    // Quality (for Vorbis)
    if (settings.compressionFormat == 1) {
        if (ImGui::SliderInt("Quality", &settings.quality, 0, 100)) {
            // Settings changed
        }
    }
    
    // Sample Rate Setting
    const char* sampleRateOptions[] = { "Preserve Sample Rate", "Optimize Sample Rate" };
    if (ImGui::Combo("Sample Rate Setting", &settings.sampleRateSetting, sampleRateOptions, IM_ARRAYSIZE(sampleRateOptions))) {
        // Settings changed
    }
    
    // Sample Rate Override
    static int sampleRateOverride = 0;
    if (settings.sampleRateSetting == 1) {
        const int sampleRates[] = { 8000, 11025, 16000, 22050, 44100, 48000 };
        const char* sampleRateLabels[] = { "8000 Hz", "11025 Hz", "16000 Hz", "22050 Hz", "44100 Hz", "48000 Hz" };
        int sampleRateIndex = 4; // Default to 44100
        if (ImGui::Combo("Sample Rate Override", &sampleRateIndex, sampleRateLabels, IM_ARRAYSIZE(sampleRateLabels))) {
            sampleRateOverride = sampleRates[sampleRateIndex];
        }
    }
    
    ImGui::Separator();
    
    // Apply and Reimport buttons
    if (ImGui::Button("Apply", ImVec2(100, 0))) {
        // Serialize settings to JSON
        Serialization::JSONSerializer serializer;
        serializer.BeginObject("AudioImportSettings");
        serializer.WriteBool("forceToMono", settings.forceToMono);
        serializer.WriteBool("loadInBackground", settings.loadInBackground);
        serializer.WriteBool("ambisonic", settings.ambisonic);
        serializer.WriteBool("preloadAudioData", settings.preloadAudioData);
        serializer.WriteBool("loadType", settings.loadType);
        serializer.WriteInt("compressionFormat", settings.compressionFormat);
        serializer.WriteInt("quality", settings.quality);
        serializer.WriteInt("sampleRateSetting", settings.sampleRateSetting);
        serializer.WriteInt("sampleRateOverride", sampleRateOverride);
        serializer.EndObject();
        
        std::string settingsJson = serializer.GetJSONString();
        if (SaveImportSettings(filePath, settingsJson)) {
            Core::Log::InfoFmt("Applied audio import settings for: %s", filePath.string().c_str());
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Revert", ImVec2(100, 0))) {
        audioSettings.erase(fileKey);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reimport", ImVec2(100, 0))) {
        // Reimport audio using EditorUtility
        if (EditorUtility::ReimportAsset(filePath.string())) {
            Core::Log::InfoFmt("Reimported audio: %s", filePath.string().c_str());
        } else {
            Core::Log::ErrorFmt("Failed to reimport audio: %s", filePath.string().c_str());
        }
    }
}

bool ProjectPanel::LoadImportSettings(const fs::path& filePath, std::string& settingsJson) {
    fs::path metaPath = GetMetaFilePath(filePath);
    if (!fs::exists(metaPath)) {
        return false;
    }
    
    std::ifstream file(metaPath);
    if (!file.is_open()) {
        return false;
    }
    
    settingsJson.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    return true;
}

bool ProjectPanel::SaveImportSettings(const fs::path& filePath, const std::string& settingsJson) {
    fs::path metaPath = GetMetaFilePath(filePath);
    
    std::ofstream file(metaPath);
    if (!file.is_open()) {
        return false;
    }
    
    file << settingsJson;
    file.close();
    return true;
}

fs::path ProjectPanel::GetMetaFilePath(const fs::path& assetPath) const {
    return fs::path(assetPath.string() + ".meta");
}

void ProjectPanel::RenderDependencies(const fs::path& filePath) {
    std::vector<std::string> dependencies = GetAssetDependencies(filePath.string());
    
    if (dependencies.empty()) {
        ImGui::Text("No dependencies found");
    } else {
        ImGui::Text("Dependencies (%zu):", dependencies.size());
        ImGui::Separator();
        
        for (const auto& dep : dependencies) {
            if (ImGui::Selectable(dep.c_str())) {
                // Select dependency in project panel
                fs::path depPath(dep);
                if (fs::exists(depPath)) {
                    previewFilePath_ = dep;
                    infoAssetPath_ = dep;
                    selectedPath_ = depPath.parent_path().string();
                }
            }
        }
    }
}

void ProjectPanel::RenderReferences(const fs::path& filePath) {
    std::vector<std::string> references = FindAssetReferences(filePath.string());
    
    if (references.empty()) {
        ImGui::Text("No references found");
    } else {
        ImGui::Text("References (%zu):", references.size());
        ImGui::Separator();
        
        for (const auto& ref : references) {
            if (ImGui::Selectable(ref.c_str())) {
                // Select reference in project panel
                fs::path refPath(ref);
                if (fs::exists(refPath)) {
                    previewFilePath_ = ref;
                    infoAssetPath_ = ref;
                    selectedPath_ = refPath.parent_path().string();
                }
            }
        }
    }
}

void ProjectPanel::RenderTagFilter() {
    auto& tagManager = AssetTagManager::GetInstance();
    auto allTags = tagManager.GetAllTags();
    
    ImGui::Text("Tag Filter:");
    ImGui::SameLine();
    
    if (ImGui::Checkbox("Enable", &useTagFilter_)) {
        // Filter state changed
    }
    
    if (useTagFilter_) {
        ImGui::Indent();
        
        // Selected tags (required)
        if (!allTags.empty()) {
            ImGui::Text("Required Tags:");
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));
            for (const auto& tag : allTags) {
                bool isSelected = selectedTags_.find(tag) != selectedTags_.end();
                ImU32 color = tagManager.GetTagColor(tag);
                
                ImGui::PushStyleColor(ImGuiCol_Button, isSelected ? color : IM_COL32(60, 60, 60, 255));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
                
                if (ImGui::Button(tag.c_str())) {
                    if (isSelected) {
                        selectedTags_.erase(tag);
                    } else {
                        selectedTags_.insert(tag);
                        excludedTags_.erase(tag); // Can't be both required and excluded
                    }
                }
                
                ImGui::PopStyleColor(3);
                ImGui::SameLine();
            }
            ImGui::PopStyleVar();
            ImGui::NewLine();
        }
        
        // Excluded tags
        if (!allTags.empty()) {
            ImGui::Text("Excluded Tags:");
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));
            for (const auto& tag : allTags) {
                bool isExcluded = excludedTags_.find(tag) != excludedTags_.end();
                ImU32 color = tagManager.GetTagColor(tag);
                
                ImGui::PushStyleColor(ImGuiCol_Button, isExcluded ? color : IM_COL32(60, 60, 60, 255));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
                
                if (ImGui::Button(("!" + tag).c_str())) {
                    if (isExcluded) {
                        excludedTags_.erase(tag);
                    } else {
                        excludedTags_.insert(tag);
                        selectedTags_.erase(tag); // Can't be both required and excluded
                    }
                }
                
                ImGui::PopStyleColor(3);
                ImGui::SameLine();
            }
            ImGui::PopStyleVar();
            ImGui::NewLine();
        }
        
        // Clear filters button
        if (ImGui::Button("Clear Filters")) {
            selectedTags_.clear();
            excludedTags_.clear();
        }
        
        ImGui::Unindent();
    }
}

void ProjectPanel::RenderTagEditor(const fs::path& filePath) {
    auto& tagManager = AssetTagManager::GetInstance();
    auto guid = Asset::AssetDatabase::GetInstance().GetGUIDFromPath(filePath.string());
    
    if (!guid.IsValid()) {
        ImGui::TextDisabled("Asset not registered in database");
        return;
    }
    
    auto currentTags = tagManager.GetTags(guid);
    auto allTags = tagManager.GetAllTags();
    
    ImGui::Text("Tags:");
    
    // Display current tags
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));
    for (const auto& tag : currentTags) {
        ImU32 color = tagManager.GetTagColor(tag);
        ImGui::PushStyleColor(ImGuiCol_Button, color);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
        
        if (ImGui::Button(tag.c_str())) {
            // Click to remove tag
            tagManager.RemoveTag(guid, tag);
        }
        
        ImGui::PopStyleColor(3);
        ImGui::SameLine();
    }
    ImGui::PopStyleVar();
    ImGui::NewLine();
    
    // Add tag dropdown
    static char newTagBuffer[64] = {0};
    ImGui::InputText("##NewTag", newTagBuffer, sizeof(newTagBuffer));
    ImGui::SameLine();
    if (ImGui::Button("Add Tag")) {
        std::string newTag(newTagBuffer);
        if (!newTag.empty() && currentTags.find(newTag) == currentTags.end()) {
            tagManager.AddTag(guid, newTag);
            memset(newTagBuffer, 0, sizeof(newTagBuffer));
        }
    }
    
    // Quick add from existing tags
    if (!allTags.empty()) {
        ImGui::Text("Quick Add:");
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));
        for (const auto& tag : allTags) {
            if (currentTags.find(tag) == currentTags.end()) {
                ImU32 color = tagManager.GetTagColor(tag);
                ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(60, 60, 60, 255));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
                
                if (ImGui::Button(("+ " + tag).c_str())) {
                    tagManager.AddTag(guid, tag);
                }
                
                ImGui::PopStyleColor(3);
                ImGui::SameLine();
            }
        }
        ImGui::PopStyleVar();
    }
}

bool ProjectPanel::MatchesTagFilter(const fs::path& filePath) const {
    if (!useTagFilter_) {
        return true;
    }
    
    auto& tagManager = AssetTagManager::GetInstance();
    auto guid = Asset::AssetDatabase::GetInstance().GetGUIDFromPath(filePath.string());
    
    if (!guid.IsValid()) {
        // If no GUID, only show if no tags are required
        return selectedTags_.empty();
    }
    
    auto assetTags = tagManager.GetTags(guid);
    
    // Check required tags
    for (const auto& requiredTag : selectedTags_) {
        if (assetTags.find(requiredTag) == assetTags.end()) {
            return false;
        }
    }
    
    // Check excluded tags
    for (const auto& excludedTag : excludedTags_) {
        if (assetTags.find(excludedTag) != assetTags.end()) {
            return false;
        }
    }
    
    return true;
}

void ProjectPanel::RenderAdvancedSearch() {
    ImGui::Indent();
    ImGui::BeginChild("AdvancedSearch", ImVec2(0, 100), true);
    
    // Type filter dropdown
    ImGui::Text("Type Filter:");
    ImGui::SameLine();
    
    const char* assetTypes[] = {
        "All", "Texture", "Mesh", "Material", "Shader", "Prefab", 
        "Scene", "Script", "Audio", "Animation", "Font"
    };
    
    static int selectedTypeIndex = 0;
    if (ImGui::Combo("##TypeFilter", &selectedTypeIndex, assetTypes, IM_ARRAYSIZE(assetTypes))) {
        if (selectedTypeIndex == 0) {
            typeFilter_.clear();
        } else {
            typeFilter_ = assetTypes[selectedTypeIndex];
        }
    }
    
    // Search options
    ImGui::Text("Search Options:");
    static bool caseSensitive = false;
    static bool wholeWords = false;
    static bool regexMode = false;
    
    ImGui::Checkbox("Case Sensitive", &caseSensitive);
    ImGui::SameLine();
    ImGui::Checkbox("Whole Words", &wholeWords);
    ImGui::SameLine();
    ImGui::Checkbox("Regex", &regexMode);
    
    // Search history
    if (!searchHistory_.empty()) {
        ImGui::Text("History:");
        ImGui::SameLine();
        if (ImGui::Button("◄")) {
            if (currentSearchHistoryIndex_ > 0) {
                currentSearchHistoryIndex_--;
                strncpy_s(searchFilter_, searchHistory_[currentSearchHistoryIndex_].c_str(), sizeof(searchFilter_) - 1);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("►")) {
            if (currentSearchHistoryIndex_ < static_cast<int>(searchHistory_.size()) - 1) {
                currentSearchHistoryIndex_++;
                strncpy_s(searchFilter_, searchHistory_[currentSearchHistoryIndex_].c_str(), sizeof(searchFilter_) - 1);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Clear History")) {
            searchHistory_.clear();
            currentSearchHistoryIndex_ = -1;
        }
    }
    
    ImGui::EndChild();
    ImGui::Unindent();
}

bool ProjectPanel::MatchesAdvancedSearch(const fs::path& filePath) const {
    // Type filter
    if (!typeFilter_.empty() && !filePath.empty() && fs::is_regular_file(filePath)) {
        std::string assetType = GetAssetType(filePath);
        if (assetType != typeFilter_) {
            return false;
        }
    }
    
    // Additional search criteria can be added here
    return true;
}

std::string ProjectPanel::GetAssetType(const fs::path& filePath) const {
    std::string ext = filePath.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    // Map extensions to asset types
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".bmp" || ext == ".dds") {
        return "Texture";
    } else if (ext == ".obj" || ext == ".fbx" || ext == ".dae" || ext == ".gltf" || ext == ".glb") {
        return "Mesh";
    } else if (ext == ".mat") {
        return "Material";
    } else if (ext == ".shader") {
        return "Shader";
    } else if (ext == ".prefab") {
        return "Prefab";
    } else if (ext == ".scene") {
        return "Scene";
    } else if (ext == ".cs" || ext == ".cpp" || ext == ".h") {
        return "Script";
    } else if (ext == ".wav" || ext == ".ogg" || ext == ".mp3") {
        return "Audio";
    } else if (ext == ".anim" || ext == ".fbx") {
        return "Animation";
    } else if (ext == ".ttf" || ext == ".otf") {
        return "Font";
    }
    
    return "Unknown";
}

std::vector<std::string> ProjectPanel::FindAssetReferences(const std::string& assetPath) {
    std::vector<std::string> references;
    
    if (projectRoot_.empty() || !fs::exists(projectRoot_)) {
        return references;
    }
    
    fs::path assetPathObj(assetPath);
    std::string assetName = assetPathObj.filename().string();
    std::string assetPathStr = assetPath;
    
    // Search through all files in project
    try {
        for (const auto& entry : fs::recursive_directory_iterator(projectRoot_)) {
            if (entry.is_regular_file()) {
                std::string ext = entry.path().extension().string();
                
                // Check JSON files (scenes, prefabs, materials, etc.)
                if (ext == ".scene" || ext == ".prefab" || ext == ".mat") {
                    std::ifstream file(entry.path());
                    if (file.is_open()) {
                        std::string content((std::istreambuf_iterator<char>(file)), 
                                           std::istreambuf_iterator<char>());
                        file.close();
                        
                        // Simple search for asset path or name
                        if (content.find(assetPathStr) != std::string::npos ||
                            content.find(assetName) != std::string::npos) {
                            references.push_back(entry.path().string());
                        }
                    }
                }
            }
        }
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("Error searching for references: %s", e.what());
    }
    
    return references;
}

std::vector<std::string> ProjectPanel::GetAssetDependencies(const std::string& assetPath) {
    std::vector<std::string> dependencies;
    
    if (!fs::exists(assetPath)) {
        return dependencies;
    }
    
    fs::path assetPathObj(assetPath);
    std::string ext = assetPathObj.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    // For materials, check shader and texture dependencies
    if (ext == ".mat") {
        std::ifstream file(assetPath);
        if (file.is_open()) {
            std::string content((std::istreambuf_iterator<char>(file)), 
                               std::istreambuf_iterator<char>());
            file.close();
            
            // Parse JSON to find dependencies
            try {
                Serialization::JSONDeserializer deserializer(content);
                if (deserializer.BeginObject("Material")) {
                    std::string shaderPath;
                    if (deserializer.ReadString("shader", shaderPath)) {
                        if (!shaderPath.empty() && fs::exists(shaderPath)) {
                            dependencies.push_back(shaderPath);
                        }
                    }
                    
                    // Check texture properties
                    if (deserializer.BeginObject("properties")) {
                        // Look for texture references in properties
                        // This is simplified - full implementation would iterate all properties
                        std::string mainTex, normalMap, emissionMap;
                        if (deserializer.ReadString("_MainTex", mainTex) && !mainTex.empty() && fs::exists(mainTex)) {
                            dependencies.push_back(mainTex);
                        }
                        if (deserializer.ReadString("_BumpMap", normalMap) && !normalMap.empty() && fs::exists(normalMap)) {
                            dependencies.push_back(normalMap);
                        }
                        if (deserializer.ReadString("_EmissionMap", emissionMap) && !emissionMap.empty() && fs::exists(emissionMap)) {
                            dependencies.push_back(emissionMap);
                        }
                        deserializer.EndObject();
                    }
                    deserializer.EndObject();
                }
            } catch (...) {
                // Fallback to simple string search
                size_t shaderPos = content.find("\"shader\"");
                if (shaderPos != std::string::npos) {
                    size_t valueStart = content.find(':', shaderPos);
                    if (valueStart != std::string::npos) {
                        size_t quoteStart = content.find('"', valueStart);
                        if (quoteStart != std::string::npos) {
                            size_t quoteEnd = content.find('"', quoteStart + 1);
                            if (quoteEnd != std::string::npos) {
                                std::string shaderPath = content.substr(quoteStart + 1, quoteEnd - quoteStart - 1);
                                if (!shaderPath.empty() && fs::exists(shaderPath)) {
                                    dependencies.push_back(shaderPath);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    // For prefabs, check GameObject references (mesh, material, etc.)
    if (ext == ".prefab") {
        std::ifstream file(assetPath);
        if (file.is_open()) {
            std::string content((std::istreambuf_iterator<char>(file)), 
                               std::istreambuf_iterator<char>());
            file.close();
            
            // Parse prefab JSON to find asset references
            try {
                Serialization::JSONDeserializer deserializer(content);
                if (deserializer.BeginObject("Prefab")) {
                    // Check for mesh references
                    std::string meshPath;
                    if (deserializer.ReadString("mesh", meshPath) && !meshPath.empty() && fs::exists(meshPath)) {
                        dependencies.push_back(meshPath);
                    }
                    
                    // Check components for asset references
                    if (deserializer.BeginArray("components")) {
                        size_t compCount = deserializer.GetArraySize();
                        for (size_t i = 0; i < compCount; ++i) {
                            if (deserializer.BeginObject("")) {
                                std::string meshRef, materialRef;
                                if (deserializer.ReadString("mesh", meshRef) && !meshRef.empty() && fs::exists(meshRef)) {
                                    dependencies.push_back(meshRef);
                                }
                                if (deserializer.ReadString("material", materialRef) && !materialRef.empty() && fs::exists(materialRef)) {
                                    dependencies.push_back(materialRef);
                                }
                                deserializer.EndObject();
                            }
                        }
                        deserializer.EndArray();
                    }
                    deserializer.EndObject();
                }
            } catch (...) {
                // Fallback: simple search for common asset extensions
                std::vector<std::string> assetExtensions = {".mesh", ".mat", ".png", ".jpg", ".prefab"};
                for (const auto& assetExt : assetExtensions) {
                    size_t pos = content.find(assetExt);
                    while (pos != std::string::npos) {
                        // Try to extract path
                        size_t start = content.rfind('"', pos);
                        size_t end = content.find('"', pos + assetExt.length());
                        if (start != std::string::npos && end != std::string::npos) {
                            std::string depPath = content.substr(start + 1, end - start - 1);
                            if (fs::exists(depPath)) {
                                dependencies.push_back(depPath);
                            }
                        }
                        pos = content.find(assetExt, pos + 1);
                    }
                }
            }
        }
    }
    
    // For scenes, check all referenced assets
    if (ext == ".scene") {
        std::ifstream file(assetPath);
        if (file.is_open()) {
            std::string content((std::istreambuf_iterator<char>(file)), 
                               std::istreambuf_iterator<char>());
            file.close();
            
            // Parse scene JSON to find asset references
            try {
                Serialization::JSONDeserializer deserializer(content);
                if (deserializer.BeginObject("Scene")) {
                    // Check GameObjects for component asset references
                    if (deserializer.BeginArray("gameObjects")) {
                        size_t goCount = deserializer.GetArraySize();
                        for (size_t i = 0; i < goCount; ++i) {
                            if (deserializer.BeginObject("")) {
                                // Check components
                                if (deserializer.BeginArray("components")) {
                                    size_t compCount = deserializer.GetArraySize();
                                    for (size_t j = 0; j < compCount; ++j) {
                                        if (deserializer.BeginObject("")) {
                                            std::string meshRef, materialRef, prefabRef;
                                            if (deserializer.ReadString("mesh", meshRef) && !meshRef.empty() && fs::exists(meshRef)) {
                                                dependencies.push_back(meshRef);
                                            }
                                            if (deserializer.ReadString("material", materialRef) && !materialRef.empty() && fs::exists(materialRef)) {
                                                dependencies.push_back(materialRef);
                                            }
                                            if (deserializer.ReadString("prefab", prefabRef) && !prefabRef.empty() && fs::exists(prefabRef)) {
                                                dependencies.push_back(prefabRef);
                                            }
                                            deserializer.EndObject();
                                        }
                                    }
                                    deserializer.EndArray();
                                }
                                deserializer.EndObject();
                            }
                        }
                        deserializer.EndArray();
                    }
                    deserializer.EndObject();
                }
            } catch (...) {
                // Fallback: simple search
            }
        }
    }
    
    // Use AssetDatabase to get dependencies if available
    auto guid = Asset::AssetDatabase::GetInstance().GetGUIDFromPath(assetPath);
    if (guid.IsValid()) {
        auto dbDependencies = Asset::AssetDatabase::GetInstance().GetDependencies(guid);
        for (const auto& depGuid : dbDependencies) {
            std::string depPath = Asset::AssetDatabase::GetInstance().GetPathFromGUID(depGuid);
            if (!depPath.empty() && fs::exists(depPath)) {
                // Avoid duplicates
                if (std::find(dependencies.begin(), dependencies.end(), depPath) == dependencies.end()) {
                    dependencies.push_back(depPath);
                }
            }
        }
    }
    
    return dependencies;
}

} // namespace UI
} // namespace Engine
