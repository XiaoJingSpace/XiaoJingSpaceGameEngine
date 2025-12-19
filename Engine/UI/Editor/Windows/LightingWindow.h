#pragma once

#include "../EditorWindow.h"
#include "../../../Systems/Rendering/LightingSystem.h"
#include <memory>
#include <string>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Lighting Window
 * 
 * Unity-style lighting window for scene lighting settings
 * Supports global illumination, lightmaps, and light probes
 */
class LightingWindow : public EditorWindow {
public:
    LightingWindow();
    ~LightingWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Scene lighting settings
    float ambientColor_[4] = {0.2f, 0.2f, 0.2f, 1.0f};
    
    // Global illumination settings
    enum class GIMode {
        Realtime,
        Baked,
        Mixed
    };
    GIMode giMode_ = GIMode::Realtime;
    int lightmapResolution_ = 1024;
    bool autoGenerate_ = false;
    
    // Lightmap settings
    float lightmapSize_ = 40.0f;
    int lightmapPadding_ = 2;
    int lightmapMaxAtlasSize_ = 1024;
    
    // Light probe settings
    bool showLightProbes_ = false;
    float lightProbeSpacing_ = 2.0f;
    
    // UI rendering
    void RenderSceneSettings();
    void RenderGISettings();
    void RenderLightmapSettings();
    void RenderLightProbeSettings();
    void RenderEnvironmentSettings();
    
    // Helper methods
    void ApplyLightingSettings();
    void BakeLightmaps();
    void GenerateLightProbes();
};

} // namespace UI
} // namespace Engine
