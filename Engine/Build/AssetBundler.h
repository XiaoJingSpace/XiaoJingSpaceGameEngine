#pragma once

#include "../Asset/AssetBundle.h"
#include "BuildOptions.h"
#include <string>
#include <vector>

namespace Engine {
namespace Build {

/**
 * @brief Asset Bundler
 * 
 * Creates AssetBundles during build process.
 * Analyzes asset dependencies and creates optimized bundles.
 */
class AssetBundler {
public:
    /**
     * @brief Build AssetBundles from assets
     * @param options Build options
     * @param assetsPath Path to assets directory
     * @param outputPath Output path for bundles
     * @return true if successful
     */
    static bool BuildBundles(const BuildOptions& options, 
                             const std::string& assetsPath,
                             const std::string& outputPath);
    
    /**
     * @brief Analyze asset dependencies
     * @param assetPath Path to asset
     * @return Vector of dependency GUIDs
     */
    static std::vector<std::string> AnalyzeDependencies(const std::string& assetPath);
    
    /**
     * @brief Create bundle from asset list
     * @param bundleName Bundle name
     * @param assetPaths List of asset paths to include
     * @param outputPath Output file path
     * @param compression Compression type
     * @return true if successful
     */
    static bool CreateBundle(const std::string& bundleName,
                            const std::vector<std::string>& assetPaths,
                            const std::string& outputPath,
                            Asset::AssetBundleCompression compression = Asset::AssetBundleCompression::None);

private:
    // Helper to determine bundle name from asset path
    static std::string GetBundleNameFromPath(const std::string& assetPath);
    
    // Helper to group assets into bundles
    static std::vector<std::vector<std::string>> GroupAssetsIntoBundles(
        const std::vector<std::string>& assetPaths);
};

} // namespace Build
} // namespace Engine
