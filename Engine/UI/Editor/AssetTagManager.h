#pragma once

#include "../../Core/Utils/GUID.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <set>
#include <memory>

namespace Engine {
namespace UI {

/**
 * @brief Asset Tag Manager
 * 
 * Manages tags for assets, similar to Unity's asset tagging system.
 * Tags are stored per-asset using GUID, and can be filtered/searched.
 */
class AssetTagManager {
public:
    static AssetTagManager& GetInstance();
    
    /**
     * @brief Initialize tag manager
     */
    void Initialize(const std::string& projectRoot);
    
    /**
     * @brief Shutdown and save tags
     */
    void Shutdown();
    
    /**
     * @brief Add tag to asset
     */
    void AddTag(const Utils::GUID& assetGUID, const std::string& tag);
    
    /**
     * @brief Remove tag from asset
     */
    void RemoveTag(const Utils::GUID& assetGUID, const std::string& tag);
    
    /**
     * @brief Set tags for asset (replaces existing tags)
     */
    void SetTags(const Utils::GUID& assetGUID, const std::set<std::string>& tags);
    
    /**
     * @brief Get tags for asset
     */
    std::set<std::string> GetTags(const Utils::GUID& assetGUID) const;
    
    /**
     * @brief Check if asset has tag
     */
    bool HasTag(const Utils::GUID& assetGUID, const std::string& tag) const;
    
    /**
     * @brief Get all available tags (across all assets)
     */
    std::set<std::string> GetAllTags() const;
    
    /**
     * @brief Get all assets with a specific tag
     */
    std::vector<Utils::GUID> GetAssetsWithTag(const std::string& tag) const;
    
    /**
     * @brief Get tag color (for UI display)
     */
    ImU32 GetTagColor(const std::string& tag) const;
    
    /**
     * @brief Set tag color
     */
    void SetTagColor(const std::string& tag, ImU32 color);
    
    /**
     * @brief Create new tag
     */
    void CreateTag(const std::string& tag, ImU32 color = 0);
    
    /**
     * @brief Delete tag (removes from all assets)
     */
    void DeleteTag(const std::string& tag);
    
    /**
     * @brief Filter assets by tags
     */
    std::vector<Utils::GUID> FilterAssets(const std::set<std::string>& requiredTags, 
                                         const std::set<std::string>& excludedTags = {}) const;
    
    /**
     * @brief Load tags from file
     */
    void LoadTags();
    
    /**
     * @brief Save tags to file
     */
    void SaveTags();

private:
    AssetTagManager() = default;
    ~AssetTagManager() = default;
    AssetTagManager(const AssetTagManager&) = delete;
    AssetTagManager& operator=(const AssetTagManager&) = delete;
    
    std::string projectRoot_;
    std::string tagsFilePath_;
    
    // Asset GUID -> Tags
    std::unordered_map<Utils::GUID, std::set<std::string>> assetTags_;
    
    // Tag -> Color mapping
    std::unordered_map<std::string, ImU32> tagColors_;
    
    // Tag -> Assets mapping (for fast lookup)
    std::unordered_map<std::string, std::set<Utils::GUID>> tagToAssets_;
    
    /**
     * @brief Generate default color for tag
     */
    ImU32 GenerateTagColor(const std::string& tag) const;
    
    /**
     * @brief Update tag-to-assets mapping
     */
    void UpdateTagMapping(const Utils::GUID& assetGUID, const std::set<std::string>& oldTags, 
                         const std::set<std::string>& newTags);
};

} // namespace UI
} // namespace Engine
