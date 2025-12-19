#pragma once

#include "Asset.h"
#include "../Core/Utils/GUID.h"
#include "../Core/Log.h"
#include "../Platform/PlatformManager.h"
#include <string>
#include <memory>
#include <unordered_map>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <cctype>

namespace Engine {
namespace Asset {

/**
 * @brief Asset manager for loading and managing assets
 * 
 * Provides:
 * - Asset loading and caching
 * - GUID-based asset lookup
 * - Path-based asset lookup
 * - Asset reference counting
 */
class AssetManager {
public:
    static AssetManager& GetInstance();

    // Load asset from file
    template<typename T>
    std::shared_ptr<T> LoadAsset(const std::string& path);

    // Load asset by GUID
    template<typename T>
    std::shared_ptr<T> LoadAsset(const Utils::GUID& guid);

    // Register asset
    void RegisterAsset(std::shared_ptr<Asset> asset);

    // Unregister asset
    void UnregisterAsset(const Utils::GUID& guid);

    // Find asset by GUID
    std::shared_ptr<Asset> FindAsset(const Utils::GUID& guid) const;

    // Find asset by path
    std::shared_ptr<Asset> FindAssetByPath(const std::string& path) const;

    // Get all assets of type
    template<typename T>
    std::vector<std::shared_ptr<T>> GetAllAssets() const;

    // Clear all assets
    void Clear();

private:
    AssetManager() = default;
    ~AssetManager() = default;
    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    std::unordered_map<Utils::GUID, std::shared_ptr<Asset>> m_assetsByGUID;
    std::unordered_map<std::string, Utils::GUID> m_assetsByPath;
    
    // Helper methods for loading different asset types
    std::shared_ptr<Asset> LoadTextureAsset(const std::string& path);
    std::shared_ptr<Asset> LoadMeshAsset(const std::string& path);
    std::shared_ptr<Asset> LoadAudioAsset(const std::string& path);
    std::shared_ptr<Asset> LoadShaderAsset(const std::string& path);
    std::shared_ptr<Asset> LoadMaterialAsset(const std::string& path);
    std::shared_ptr<Asset> LoadAnimationClipAsset(const std::string& path);
    std::shared_ptr<Asset> LoadTimelineAsset(const std::string& path);
    std::shared_ptr<Asset> LoadPrefabAsset(const std::string& path);
    
    // Detect asset type from file extension
    std::string DetectAssetType(const std::string& path) const;
};

// Template implementations
template<typename T>
std::shared_ptr<T> AssetManager::LoadAsset(const std::string& path) {
    // Check if already loaded
    auto it = m_assetsByPath.find(path);
    if (it != m_assetsByPath.end()) {
        auto asset = FindAsset(it->second);
        return std::dynamic_pointer_cast<T>(asset);
    }

    // Detect asset type and load accordingly
    std::string assetType = DetectAssetType(path);
    std::shared_ptr<Asset> loadedAsset = nullptr;
    
    if (assetType == "Texture") {
        loadedAsset = LoadTextureAsset(path);
    } else if (assetType == "Mesh") {
        loadedAsset = LoadMeshAsset(path);
    } else if (assetType == "AudioClip") {
        loadedAsset = LoadAudioAsset(path);
    } else if (assetType == "Shader") {
        loadedAsset = LoadShaderAsset(path);
    } else if (assetType == "Material") {
        loadedAsset = LoadMaterialAsset(path);
    } else if (assetType == "AnimationClip") {
        loadedAsset = LoadAnimationClipAsset(path);
    } else if (assetType == "TimelineAsset") {
        loadedAsset = LoadTimelineAsset(path);
    } else if (assetType == "Prefab") {
        loadedAsset = LoadPrefabAsset(path);
    } else {
        Core::Log::WarningFmt("AssetManager::LoadAsset: Unknown asset type for file '%s'", path.c_str());
        return nullptr;
    }
    
    if (loadedAsset) {
        return std::dynamic_pointer_cast<T>(loadedAsset);
    }
    
    return nullptr;
}

template<typename T>
std::shared_ptr<T> AssetManager::LoadAsset(const Utils::GUID& guid) {
    auto asset = FindAsset(guid);
    return std::dynamic_pointer_cast<T>(asset);
}

template<typename T>
std::vector<std::shared_ptr<T>> AssetManager::GetAllAssets() const {
    std::vector<std::shared_ptr<T>> result;
    for (const auto& pair : m_assetsByGUID) {
        auto asset = std::dynamic_pointer_cast<T>(pair.second);
        if (asset) {
            result.push_back(asset);
        }
    }
    return result;
}

} // namespace Asset
} // namespace Engine
