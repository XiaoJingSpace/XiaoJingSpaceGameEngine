#pragma once

#include "../EditorWindow.h"
#include "../../../Asset/PrefabManager.h"
#include <memory>
#include <string>

namespace Engine {
namespace UI {

/**
 * @brief Prefab Mode Window
 * 
 * Unity-style prefab mode for editing prefabs in isolation
 * Supports prefab scene view, hierarchy view, and override editing
 */
class PrefabModeWindow : public EditorWindow {
public:
    PrefabModeWindow();
    ~PrefabModeWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Current prefab being edited
    std::shared_ptr<Asset::PrefabAsset> currentPrefab_;
    
    // Prefab mode state
    bool showSceneView_ = true;
    bool showHierarchy_ = true;
    
    // UI rendering
    void RenderToolbar();
    void RenderPrefabSceneView();
    void RenderPrefabHierarchy();
    void RenderOverrideList();
    
    // Prefab editing
    void ApplyPrefabChanges();
    void RevertPrefabChanges();
};

} // namespace UI
} // namespace Engine
