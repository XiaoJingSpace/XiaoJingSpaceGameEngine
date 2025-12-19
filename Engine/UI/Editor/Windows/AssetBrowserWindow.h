#pragma once

#include "../EditorWindow.h"
#include <string>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Asset Browser Window
 * 
 * Advanced asset browser with search and filtering
 */
class AssetBrowserWindow : public EditorWindow {
public:
    AssetBrowserWindow();
    ~AssetBrowserWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;

private:
    char searchFilter_[256];
    std::string selectedPath_;
    std::string currentDirectory_;
    
    void RenderDirectoryTree(const std::string& path, int depth = 0);
    void RenderAssetList(const std::string& path);
    bool MatchesFilter(const std::string& name) const;
};

} // namespace UI
} // namespace Engine
