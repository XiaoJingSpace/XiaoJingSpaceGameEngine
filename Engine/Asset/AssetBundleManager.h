#pragma once

#include "AssetBundle.h"
#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

namespace Engine {
namespace Asset {

/**
 * @brief AssetBundle Manager
 * 
 * Manages loading and unloading of AssetBundles.
 * Handles dependency resolution and loading order.
 */
class AssetBundleManager {
public:
    static AssetBundleManager& GetInstance();
    
    /**
     * @brief Load AssetBundle from file
     * @param bundleName Bundle name
     * @param filePath Path to bundle file
     * @return Loaded bundle, or nullptr if failed
     */
    std::shared_ptr<AssetBundle> LoadBundle(const std::string& bundleName, const std::string& filePath);
    
    /**
     * @brief Unload AssetBundle
     * @param bundleName Bundle name
     */
    void UnloadBundle(const std::string& bundleName);
    
    /**
     * @brief Get loaded bundle
     * @param bundleName Bundle name
     * @return Bundle, or nullptr if not loaded
     */
    std::shared_ptr<AssetBundle> GetBundle(const std::string& bundleName);
    
    /**
     * @brief Check if bundle is loaded
     */
    bool IsBundleLoaded(const std::string& bundleName) const;
    
    /**
     * @brief Load bundle and all dependencies
     * @param bundleName Bundle name
     * @param filePath Path to bundle file
     * @return true if successful
     */
    bool LoadBundleWithDependencies(const std::string& bundleName, const std::string& filePath);
    
    /**
     * @brief Unload all bundles
     */
    void UnloadAll();
    
    /**
     * @brief Set base path for bundles
     */
    void SetBasePath(const std::string& basePath) { m_basePath = basePath; }
    
    /**
     * @brief Get base path
     */
    const std::string& GetBasePath() const { return m_basePath; }

private:
    AssetBundleManager() = default;
    ~AssetBundleManager() = default;
    AssetBundleManager(const AssetBundleManager&) = delete;
    AssetBundleManager& operator=(const AssetBundleManager&) = delete;
    
    std::unordered_map<std::string, std::shared_ptr<AssetBundle>> m_bundles;
    std::string m_basePath;
    
    // Dependency resolution
    std::vector<std::string> ResolveDependencies(const std::string& bundleName);
    bool LoadDependencies(const AssetBundle& bundle);
};

} // namespace Asset
} // namespace Engine
