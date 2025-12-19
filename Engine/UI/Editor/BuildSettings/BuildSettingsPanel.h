#pragma once

#include "../EditorWindow.h"
#include "../../../Build/BuildOptions.h"
#include <string>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Build Settings Panel
 * 
 * Unity-style Build Settings window
 */
class BuildSettingsPanel : public EditorWindow {
public:
    BuildSettingsPanel();
    ~BuildSettingsPanel() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    Build::BuildOptions buildOptions_;
    
    // UI state
    std::vector<std::string> sceneList_;
    int selectedPlatform_ = 0;
    int selectedArchitecture_ = 0;
    int selectedScriptingBackend_ = 0;
    int selectedCompression_ = 0;
    
    bool developmentBuild_ = false;
    bool scriptDebugging_ = false;
    bool autoconnectProfiler_ = false;
    bool deepProfilingSupport_ = false;
    bool scriptsOnlyBuild_ = false;
    
    char outputPathBuffer_[512];
    
    void RenderSceneList();
    void RenderPlatformSelector();
    void RenderBuildOptions();
    void RenderBuildButtons();
    
    void LoadBuildSettings();
    void SaveBuildSettings();
    void ExecuteBuild();
    void ExecuteBuildAndRun();
    void RunExecutable(const std::string& exePath);
};

} // namespace UI
} // namespace Engine
