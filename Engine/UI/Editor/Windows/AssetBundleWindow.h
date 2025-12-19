#pragma once

#include "../EditorWindow.h"
#include <memory>
#include <string>
#include <vector>
#include <map>

namespace Engine {
namespace UI {

/**
 * @brief Asset Bundle Window
 * 
 * Unity-style asset bundle window for creating and managing asset bundles
 */
class AssetBundleWindow : public EditorWindow {
public:
    AssetBundleWindow();
    ~AssetBundleWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Asset bundle structure
    struct AssetBundleInfo {
        std::string name;
        std::string path;
        std::vector<std::string> assetPaths;
        bool isBuilt = false;
    };
    
    // Asset bundles
    std::map<std::string, AssetBundleInfo> assetBundles_;
    std::string selectedBundleName_;
    
    // UI rendering
    void RenderToolbar();
    void RenderBundleList();
    void RenderBundleDetails();
    void RenderAssetList();
    
    // Asset bundle operations
    void CreateBundle(const std::string& name);
    void DeleteBundle(const std::string& name);
    void BuildBundle(const std::string& name);
    void AddAssetToBundle(const std::string& bundleName, const std::string& assetPath);
    void RemoveAssetFromBundle(const std::string& bundleName, const std::string& assetPath);
};

} // namespace UI
} // namespace Engine
