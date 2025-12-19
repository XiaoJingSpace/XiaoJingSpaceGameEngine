#pragma once

#include "Asset.h"
#include "../Core/Utils/GUID.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>

namespace Engine {
namespace Asset {

/**
 * @brief Asset Database
 * 
 * Manages asset indexing, GUID mapping, and dependency tracking
 */
class AssetDatabase {
public:
    static AssetDatabase& GetInstance();
    
    /**
     * @brief Initialize asset database
     */
    void Initialize(const std::string& assetsPath);
    
    /**
     * @brief Refresh asset database (scan for assets)
     */
    void Refresh();
    
    /**
     * @brief Get asset GUID by path
     */
    Utils::GUID GetGUIDFromPath(const std::string& path) const;
    
    /**
     * @brief Get asset path by GUID
     */
    std::string GetPathFromGUID(const Utils::GUID& guid) const;
    
    /**
     * @brief Register asset
     */
    void RegisterAsset(const std::string& path, const Utils::GUID& guid, const std::string& type);
    
    /**
     * @brief Unregister asset
     */
    void UnregisterAsset(const std::string& path);
    
    /**
     * @brief Find assets by type
     */
    std::vector<std::string> FindAssetsByType(const std::string& type) const;
    
    /**
     * @brief Get asset dependencies
     */
    std::vector<Utils::GUID> GetDependencies(const Utils::GUID& guid) const;
    
    /**
     * @brief Add dependency
     */
    void AddDependency(const Utils::GUID& asset, const Utils::GUID& dependency);
    
    /**
     * @brief Get all assets
     */
    std::vector<std::string> GetAllAssets() const;
    
    /**
     * @brief Import asset (load and register)
     */
    bool ImportAsset(const std::string& path);
    
    /**
     * @brief Reimport asset (reload)
     */
    bool ReimportAsset(const std::string& path);
    
    /**
     * @brief Move asset to new path
     */
    bool MoveAsset(const std::string& oldPath, const std::string& newPath);
    
    /**
     * @brief Delete asset
     */
    bool DeleteAsset(const std::string& path);
    
    /**
     * @brief Create asset at path
     */
    bool CreateAsset(const std::string& path, const std::string& type);
    
    /**
     * @brief Save all assets
     */
    void SaveAssets();
    
    /**
     * @brief Load asset at path
     */
    std::shared_ptr<Asset> LoadAssetAtPath(const std::string& path);
    
    /**
     * @brief Load all assets at path (for folders)
     */
    std::vector<std::shared_ptr<Asset>> LoadAllAssetsAtPath(const std::string& path);
    
    /**
     * @brief Find assets matching filter
     * @param filter Filter string (supports wildcards like *.png)
     * @param typeFilter Optional type filter
     */
    std::vector<std::string> FindAssets(const std::string& filter, const std::string& typeFilter = "") const;
    
    /**
     * @brief Get asset path (GUID to path conversion)
     */
    std::string GUIDToAssetPath(const Utils::GUID& guid) const {
        return GetPathFromGUID(guid);
    }
    
    /**
     * @brief Get asset GUID (path to GUID conversion)
     */
    Utils::GUID AssetPathToGUID(const std::string& path) const {
        return GetGUIDFromPath(path);
    }

private:
    AssetDatabase() = default;
    ~AssetDatabase() = default;
    AssetDatabase(const AssetDatabase&) = delete;
    AssetDatabase& operator=(const AssetDatabase&) = delete;
    
    std::string assetsPath_;
    std::unordered_map<std::string, Utils::GUID> pathToGUID_;
    std::unordered_map<Utils::GUID, std::string> guidToPath_;
    std::unordered_map<Utils::GUID, std::string> guidToType_;
    std::unordered_map<Utils::GUID, std::vector<Utils::GUID>> dependencies_;
    
    void ScanDirectory(const std::string& directory);
    bool IsAssetFile(const std::string& path) const;
};

} // namespace Asset
} // namespace Engine
