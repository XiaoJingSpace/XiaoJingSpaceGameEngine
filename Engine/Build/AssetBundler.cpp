#include "AssetBundler.h"
#include "../Asset/AssetBundle.h"
#include "../Asset/AssetManager.h"
#include "../Asset/AssetDatabase.h"
#include "../Core/Log.h"
#include <filesystem>
#include <algorithm>
#include <unordered_map>

namespace Engine {
namespace Build {

bool AssetBundler::BuildBundles(const BuildOptions& options,
                                const std::string& assetsPath,
                                const std::string& outputPath) {
    namespace fs = std::filesystem;
    
    if (!fs::exists(assetsPath)) {
        Core::Log::ErrorFmt("AssetBundler::BuildBundles: Assets path does not exist: %s", assetsPath.c_str());
        return false;
    }
    
    // Create output directory
    fs::create_directories(outputPath);
    
    // Get all assets
    auto& assetDatabase = Asset::AssetDatabase::GetInstance();
    std::vector<std::string> allAssets = assetDatabase.GetAllAssets();
    
    if (allAssets.empty()) {
        Core::Log::Warning("AssetBundler::BuildBundles: No assets found");
        return true; // Not an error, just no assets to bundle
    }
    
    // Group assets into bundles
    auto bundleGroups = GroupAssetsIntoBundles(allAssets);
    
    // Create bundles
    Asset::AssetBundleCompression compression = Asset::AssetBundleCompression::None;
    if (options.compression != CompressionType::None) {
        // Map CompressionType to AssetBundleCompression
        switch (options.compression) {
            case CompressionType::LZ4:
                compression = Asset::AssetBundleCompression::LZ4;
                break;
            case CompressionType::LZMA:
                compression = Asset::AssetBundleCompression::LZMA;
                break;
            default:
                compression = Asset::AssetBundleCompression::LZ4; // Default to LZ4
                break;
        }
    }
    
    for (size_t i = 0; i < bundleGroups.size(); ++i) {
        const auto& assetGroup = bundleGroups[i];
        std::string bundleName = "bundle_" + std::to_string(i);
        
        std::string bundlePath = (fs::path(outputPath) / (bundleName + ".bundle")).string();
        
        if (!CreateBundle(bundleName, assetGroup, bundlePath, compression)) {
            Core::Log::ErrorFmt("AssetBundler::BuildBundles: Failed to create bundle '%s'", bundleName.c_str());
            return false;
        }
    }
    
    Core::Log::InfoFmt("AssetBundler::BuildBundles: Created %zu bundles", bundleGroups.size());
    return true;
}

std::vector<std::string> AssetBundler::AnalyzeDependencies(const std::string& assetPath) {
    auto& assetDatabase = Asset::AssetDatabase::GetInstance();
    
    // Get asset GUID
    auto guid = assetDatabase.GetGUIDFromPath(assetPath);
    if (guid.IsNull()) {
        return {};
    }
    
    // Get dependencies
    auto dependencies = assetDatabase.GetDependencies(guid);
    
    // Convert GUIDs to paths
    std::vector<std::string> dependencyPaths;
    for (const auto& depGuid : dependencies) {
        std::string depPath = assetDatabase.GetPathFromGUID(depGuid);
        if (!depPath.empty()) {
            dependencyPaths.push_back(depPath);
        }
    }
    
    return dependencyPaths;
}

bool AssetBundler::CreateBundle(const std::string& bundleName,
                               const std::vector<std::string>& assetPaths,
                               const std::string& outputPath,
                               Asset::AssetBundleCompression compression) {
    auto bundle = std::make_shared<Asset::AssetBundle>(bundleName);
    bundle->SetCompression(compression);
    
    auto& assetManager = Asset::AssetManager::GetInstance();
    
    // Add assets to bundle
    for (const auto& assetPath : assetPaths) {
        // Load asset
        auto asset = assetManager.FindAssetByPath(assetPath);
        if (!asset) {
            Core::Log::WarningFmt("AssetBundler::CreateBundle: Asset not found: %s", assetPath.c_str());
            continue;
        }
        
        bundle->AddAsset(asset);
        
        // Add dependencies
        auto dependencies = AnalyzeDependencies(assetPath);
        for (const auto& depPath : dependencies) {
            std::string depBundleName = GetBundleNameFromPath(depPath);
            bundle->AddDependency(depBundleName);
        }
    }
    
    // Build bundle
    return bundle->Build(outputPath);
}

std::string AssetBundler::GetBundleNameFromPath(const std::string& assetPath) {
    namespace fs = std::filesystem;
    
    // Extract directory name as bundle name
    fs::path path(assetPath);
    fs::path parent = path.parent_path();
    
    if (parent.empty() || parent == "/" || parent == "\\") {
        return "default";
    }
    
    return parent.filename().string();
}

std::vector<std::vector<std::string>> AssetBundler::GroupAssetsIntoBundles(
    const std::vector<std::string>& assetPaths) {
    // Simple grouping: group by directory
    std::unordered_map<std::string, std::vector<std::string>> groups;
    
    for (const auto& assetPath : assetPaths) {
        std::string bundleName = GetBundleNameFromPath(assetPath);
        groups[bundleName].push_back(assetPath);
    }
    
    // Convert to vector
    std::vector<std::vector<std::string>> result;
    for (auto& pair : groups) {
        result.push_back(std::move(pair.second));
    }
    
    return result;
}

} // namespace Build
} // namespace Engine
