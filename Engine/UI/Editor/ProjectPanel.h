#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <memory>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

class AssetPreview;

/**
 * @brief Project Panel
 * 
 * Displays project assets in a folder tree structure (similar to Unity Project panel).
 * Supports browsing, searching, and basic asset operations.
 */
class ProjectPanel {
public:
    ProjectPanel();
    ~ProjectPanel() = default;
    
    /**
     * @brief Render the Project panel
     */
    void Render();
    
    /**
     * @brief Set the project root directory
     */
    void SetProjectRoot(const std::string& rootPath);
    
    /**
     * @brief Set panel title
     */
    void SetTitle(const std::string& title) { title_ = title; }
    
    /**
     * @brief Get panel title
     */
    const std::string& GetTitle() const { return title_; }
    
private:
    std::string title_ = "Project";
    std::string projectRoot_;
    
    // UI state
    char searchFilter_[256] = {0};
    std::string selectedPath_;
    std::string expandedPath_; // Currently expanded folder
    
    // Search and filter state
    bool showAdvancedSearch_ = false;
    std::string typeFilter_;  // Filter by asset type
    std::vector<std::string> searchHistory_;  // Search history
    int currentSearchHistoryIndex_ = -1;
    
    // View mode
    enum class ViewMode {
        OneColumn,  // Single column (folder tree)
        TwoColumn   // Two column (folders + assets)
    };
    ViewMode viewMode_ = ViewMode::TwoColumn;
    
    // Tag filtering
    std::set<std::string> selectedTags_;  // Tags to filter by
    std::set<std::string> excludedTags_;  // Tags to exclude
    bool useTagFilter_ = false;
    
    /**
     * @brief Render folder tree
     */
    void RenderFolderTree(const fs::path& path, int depth = 0);
    
    /**
     * @brief Render asset list
     */
    void RenderAssetList(const fs::path& path);
    
    /**
     * @brief Get file icon based on extension (deprecated, use GetFileIconTextureID)
     */
    const char* GetFileIcon(const std::string& extension) const;
    
    /**
     * @brief Get file icon texture ID for ImGui
     */
    void* GetFileIconTextureID(const std::string& extension) const;
    
    /**
     * @brief Check if path matches search filter
     */
    bool MatchesFilter(const fs::path& path) const;
    
    /**
     * @brief Render context menu for folder/file
     */
    void RenderContextMenu(const fs::path& path, bool isDirectory);
    
    /**
     * @brief Render create menu
     */
    void RenderCreateMenu(const fs::path& parentPath);
    
    /**
     * @brief Render asset preview
     */
    void RenderAssetPreview(const fs::path& filePath);
    
    /**
     * @brief Render tag filter UI
     */
    void RenderTagFilter();
    
    /**
     * @brief Render tag editor for selected asset
     */
    void RenderTagEditor(const fs::path& filePath);
    
    /**
     * @brief Check if asset matches tag filter
     */
    bool MatchesTagFilter(const fs::path& filePath) const;
    
    /**
     * @brief Render advanced search panel
     */
    void RenderAdvancedSearch();
    
    /**
     * @brief Check if asset matches advanced search criteria
     */
    bool MatchesAdvancedSearch(const fs::path& filePath) const;
    
    /**
     * @brief Get asset type from file extension
     */
    std::string GetAssetType(const fs::path& filePath) const;
    
    // Asset preview instance
    std::unique_ptr<AssetPreview> assetPreview_;
    
    // Selected file for preview
    std::string previewFilePath_;
    
    // File operation state
    std::string renamePath_;  // Path being renamed
    char renameBuffer_[256] = {0};  // Rename input buffer
    bool isRenaming_ = false;
    
    std::string deletePath_;  // Path to delete
    bool showDeleteConfirm_ = false;
    
    /**
     * @brief Handle file deletion with confirmation
     */
    void HandleDelete(const fs::path& path);
    
    /**
     * @brief Handle file/folder rename
     */
    void HandleRename(const fs::path& path);
    
    /**
     * @brief Render delete confirmation dialog
     */
    void RenderDeleteConfirmDialog();
    
    /**
     * @brief Render rename input dialog
     */
    void RenderRenameDialog();
    
    /**
     * @brief Render asset import settings panel
     */
    void RenderImportSettings(const fs::path& filePath);
    
    /**
     * @brief Render texture import settings
     */
    void RenderTextureImportSettings(const fs::path& filePath);
    
    /**
     * @brief Render mesh import settings
     */
    void RenderMeshImportSettings(const fs::path& filePath);
    
    /**
     * @brief Render audio import settings
     */
    void RenderAudioImportSettings(const fs::path& filePath);
    
    /**
     * @brief Load import settings from meta file
     */
    bool LoadImportSettings(const fs::path& filePath, std::string& settingsJson);
    
    /**
     * @brief Save import settings to meta file
     */
    bool SaveImportSettings(const fs::path& filePath, const std::string& settingsJson);
    
    /**
     * @brief Get meta file path for asset
     */
    fs::path GetMetaFilePath(const fs::path& assetPath) const;
    
    /**
     * @brief Render asset dependencies panel
     */
    void RenderDependencies(const fs::path& filePath);
    
    /**
     * @brief Render asset references panel
     */
    void RenderReferences(const fs::path& filePath);
    
    /**
     * @brief Find all assets that reference the given asset
     */
    std::vector<std::string> FindAssetReferences(const std::string& assetPath);
    
    /**
     * @brief Get asset dependencies (assets this asset depends on)
     */
    std::vector<std::string> GetAssetDependencies(const std::string& assetPath);
    
    /**
     * @brief Render asset info panel (bottom section)
     */
    void RenderAssetInfo();
    
    // Asset info panel state
    bool showImportSettings_ = false;
    bool showDependencies_ = false;
    bool showReferences_ = false;
    std::string infoAssetPath_;  // Asset path for info panel
    
    // View options
    enum class AssetViewMode {
        List,      // List view
        Grid,      // Grid view (icons)
        Details    // Details view
    };
    AssetViewMode assetViewMode_ = AssetViewMode::List;
    
    // Grid view settings
    float gridItemSize_ = 64.0f;
    
    /**
     * @brief Render asset in grid view
     */
    void RenderAssetGridItem(const fs::path& filePath);
    
    /**
     * @brief Render asset in list view
     */
    void RenderAssetListItem(const fs::path& filePath);
    
    /**
     * @brief Render asset in details view
     */
    void RenderAssetDetailsItem(const fs::path& filePath);
};

} // namespace UI
} // namespace Engine
