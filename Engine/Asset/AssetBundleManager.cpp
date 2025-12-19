#include "AssetBundleManager.h"
#include "../Core/Log.h"
#include <filesystem>
#include <algorithm>
#include <unordered_set>
#include <functional>

namespace Engine {
namespace Asset {

AssetBundleManager& AssetBundleManager::GetInstance() {
    static AssetBundleManager instance;
    return instance;
}

std::shared_ptr<AssetBundle> AssetBundleManager::LoadBundle(const std::string& bundleName, const std::string& filePath) {
    // Check if already loaded
    auto it = m_bundles.find(bundleName);
    if (it != m_bundles.end()) {
        Core::Log::WarningFmt("AssetBundleManager::LoadBundle: Bundle '%s' already loaded", bundleName.c_str());
        return it->second;
    }
    
    // Create bundle
    auto bundle = std::make_shared<AssetBundle>(bundleName);
    
    // Load from file
    std::string fullPath = filePath;
    if (!m_basePath.empty() && !std::filesystem::path(filePath).is_absolute()) {
        fullPath = m_basePath + "/" + filePath;
    }
    
    if (!bundle->LoadFromFile(fullPath)) {
        Core::Log::ErrorFmt("AssetBundleManager::LoadBundle: Failed to load bundle '%s' from '%s'", 
                            bundleName.c_str(), fullPath.c_str());
        return nullptr;
    }
    
    // Store bundle
    m_bundles[bundleName] = bundle;
    
    Core::Log::InfoFmt("AssetBundleManager::LoadBundle: Successfully loaded bundle '%s'", bundleName.c_str());
    return bundle;
}

void AssetBundleManager::UnloadBundle(const std::string& bundleName) {
    auto it = m_bundles.find(bundleName);
    if (it != m_bundles.end()) {
        it->second->Unload();
        m_bundles.erase(it);
        Core::Log::InfoFmt("AssetBundleManager::UnloadBundle: Unloaded bundle '%s'", bundleName.c_str());
    }
}

std::shared_ptr<AssetBundle> AssetBundleManager::GetBundle(const std::string& bundleName) {
    auto it = m_bundles.find(bundleName);
    if (it != m_bundles.end()) {
        return it->second;
    }
    return nullptr;
}

bool AssetBundleManager::IsBundleLoaded(const std::string& bundleName) const {
    return m_bundles.find(bundleName) != m_bundles.end();
}

bool AssetBundleManager::LoadBundleWithDependencies(const std::string& bundleName, const std::string& filePath) {
    // Resolve dependencies
    std::vector<std::string> dependencyOrder = ResolveDependencies(bundleName);
    
    // Load dependencies first
    for (const auto& depName : dependencyOrder) {
        if (!IsBundleLoaded(depName)) {
            // Try to load dependency
            std::string depPath = m_basePath + "/" + depName + ".bundle";
            if (!LoadBundle(depName, depPath)) {
                Core::Log::WarningFmt("AssetBundleManager::LoadBundleWithDependencies: Failed to load dependency '%s'", 
                                     depName.c_str());
            }
        }
    }
    
    // Load main bundle
    return LoadBundle(bundleName, filePath) != nullptr;
}

void AssetBundleManager::UnloadAll() {
    for (auto& pair : m_bundles) {
        pair.second->Unload();
    }
    m_bundles.clear();
    Core::Log::Info("AssetBundleManager::UnloadAll: Unloaded all bundles");
}

std::vector<std::string> AssetBundleManager::ResolveDependencies(const std::string& bundleName) {
    std::vector<std::string> result;
    std::unordered_set<std::string> visited;
    std::unordered_set<std::string> processing;
    
    // Helper function for topological sort (DFS)
    std::function<bool(const std::string&)> visit = [&](const std::string& name) -> bool {
        if (processing.find(name) != processing.end()) {
            // Circular dependency detected
            Core::Log::ErrorFmt("AssetBundleManager::ResolveDependencies: Circular dependency detected involving '%s'", name.c_str());
            return false;
        }
        
        if (visited.find(name) != visited.end()) {
            return true; // Already processed
        }
        
        processing.insert(name);
        
        // Get bundle to check its dependencies
        auto bundle = GetBundle(name);
        if (bundle) {
            const auto& deps = bundle->GetDependencies();
            for (const auto& dep : deps) {
                if (!visit(dep)) {
                    return false;
                }
            }
        }
        
        processing.erase(name);
        visited.insert(name);
        result.push_back(name);
        return true;
    };
    
    // Start topological sort
    if (!visit(bundleName)) {
        result.clear();
        return result;
    }
    
    // Remove the bundle itself from result (we only want dependencies)
    result.erase(std::remove(result.begin(), result.end(), bundleName), result.end());
    
    return result;
}

bool AssetBundleManager::LoadDependencies(const AssetBundle& bundle) {
    const auto& dependencies = bundle.GetDependencies();
    
    for (const auto& depName : dependencies) {
        if (!IsBundleLoaded(depName)) {
            std::string depPath = m_basePath + "/" + depName + ".bundle";
            if (!LoadBundle(depName, depPath)) {
                Core::Log::WarningFmt("AssetBundleManager::LoadDependencies: Failed to load dependency '%s'", 
                                     depName.c_str());
                return false;
            }
        }
    }
    
    return true;
}

} // namespace Asset
} // namespace Engine
