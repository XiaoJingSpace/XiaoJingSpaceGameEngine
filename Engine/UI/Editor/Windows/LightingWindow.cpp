#include "LightingWindow.h"
#include "../../../Systems/Rendering/LightingSystem.h"
#include "../../../Application/Application.h"
#include "../../../Core/Scene/Scene.h"
#include "../../EditorUtility.h"
#include "../../../Core/Log.h"
#include <imgui.h>

namespace Engine {
namespace UI {

LightingWindow::LightingWindow() {
    SetTitle("Lighting");
    SetSize(600, 800);
}

void LightingWindow::OnEnable() {
    // Initialize settings from current scene
    auto* scene = Application::Get().GetScene();
    if (scene) {
        // Load current lighting settings
        // Placeholder - would load from scene
    }
}

void LightingWindow::OnDisable() {
    // Save settings if needed
}

void LightingWindow::OnGUI() {
    // Tab bar for different settings
    if (ImGui::BeginTabBar("LightingTabs")) {
        if (ImGui::BeginTabItem("Scene")) {
            RenderSceneSettings();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Global Illumination")) {
            RenderGISettings();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Lightmaps")) {
            RenderLightmapSettings();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Light Probes")) {
            RenderLightProbeSettings();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Environment")) {
            RenderEnvironmentSettings();
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
    
    // Apply button
    ImGui::Separator();
    if (ImGui::Button("Apply Settings")) {
        ApplyLightingSettings();
    }
}

void LightingWindow::RenderSceneSettings() {
    ImGui::Text("Scene Lighting");
    ImGui::Separator();
    
    // Ambient light color
    ImGui::Text("Ambient Light");
    ImGui::ColorEdit4("Ambient Color", ambientColor_);
    
    ImGui::Spacing();
    
    // Skybox
    ImGui::Text("Skybox");
    ImGui::Text("(Skybox selection not yet implemented)");
    
    ImGui::Spacing();
    
    // Fog settings
    ImGui::Text("Fog");
    static bool fogEnabled = false;
    ImGui::Checkbox("Fog Enabled", &fogEnabled);
    if (fogEnabled) {
        static float fogDensity = 0.01f;
        static float fogStart = 0.0f;
        static float fogEnd = 100.0f;
        ImGui::DragFloat("Fog Density", &fogDensity, 0.001f, 0.0f, 1.0f);
        ImGui::DragFloat("Fog Start", &fogStart, 1.0f, 0.0f, 1000.0f);
        ImGui::DragFloat("Fog End", &fogEnd, 1.0f, 0.0f, 1000.0f);
    }
}

void LightingWindow::RenderGISettings() {
    ImGui::Text("Global Illumination");
    ImGui::Separator();
    
    // GI Mode
    ImGui::Text("GI Mode");
    const char* giModes[] = { "Realtime", "Baked", "Mixed" };
    int currentMode = static_cast<int>(giMode_);
    if (ImGui::Combo("##GIMode", &currentMode, giModes, IM_ARRAYSIZE(giModes))) {
        giMode_ = static_cast<GIMode>(currentMode);
    }
    
    ImGui::Spacing();
    
    // Lightmap resolution
    ImGui::Text("Lightmap Resolution");
    ImGui::DragInt("Resolution", &lightmapResolution_, 64, 64, 4096);
    
    ImGui::Spacing();
    
    // Auto generate
    ImGui::Checkbox("Auto Generate", &autoGenerate_);
    
    ImGui::Spacing();
    
    // Bake button
    if (ImGui::Button("Generate Lighting")) {
        BakeLightmaps();
    }
}

void LightingWindow::RenderLightmapSettings() {
    ImGui::Text("Lightmap Settings");
    ImGui::Separator();
    
    // Lightmap size
    ImGui::Text("Lightmap Size");
    ImGui::DragFloat("Size", &lightmapSize_, 1.0f, 1.0f, 100.0f);
    
    ImGui::Spacing();
    
    // Lightmap padding
    ImGui::Text("Padding");
    ImGui::DragInt("Padding", &lightmapPadding_, 1, 0, 16);
    
    ImGui::Spacing();
    
    // Max atlas size
    ImGui::Text("Max Atlas Size");
    ImGui::DragInt("Max Atlas Size", &lightmapMaxAtlasSize_, 64, 256, 4096);
    
    ImGui::Spacing();
    
    // Compression
    static bool compressLightmaps = true;
    ImGui::Checkbox("Compress Lightmaps", &compressLightmaps);
}

void LightingWindow::RenderLightProbeSettings() {
    ImGui::Text("Light Probe Settings");
    ImGui::Separator();
    
    // Show light probes
    ImGui::Checkbox("Show Light Probes", &showLightProbes_);
    
    ImGui::Spacing();
    
    // Light probe spacing
    ImGui::Text("Spacing");
    ImGui::DragFloat("Spacing", &lightProbeSpacing_, 0.1f, 0.5f, 10.0f);
    
    ImGui::Spacing();
    
    // Generate button
    if (ImGui::Button("Generate Light Probes")) {
        GenerateLightProbes();
    }
    
    ImGui::Spacing();
    
    // Light probe group settings
    ImGui::Text("Light Probe Groups");
    ImGui::Text("(Light probe group management not yet implemented)");
}

void LightingWindow::RenderEnvironmentSettings() {
    ImGui::Text("Environment Settings");
    ImGui::Separator();
    
    // Environment lighting
    ImGui::Text("Environment Lighting");
    static float environmentIntensity = 1.0f;
    ImGui::DragFloat("Intensity", &environmentIntensity, 0.1f, 0.0f, 10.0f);
    
    ImGui::Spacing();
    
    // Reflection probe settings
    ImGui::Text("Reflection Probes");
    ImGui::Text("(Reflection probe settings not yet implemented)");
}

void LightingWindow::ApplyLightingSettings() {
    // Apply lighting settings to scene
    auto* scene = Application::Get().GetScene();
    if (!scene) return;
    
    // Get lighting system
    // In a full implementation, would access LightingSystem and apply settings
    Core::Log::Info("Applying lighting settings");
    
    // Apply ambient color
    // Would call LightingSystem::SetAmbientColor(ambientColor_[0], ambientColor_[1], ambientColor_[2], ambientColor_[3]);
}

void LightingWindow::BakeLightmaps() {
    Core::Log::Info("Baking lightmaps...");
    // In a full implementation, would trigger lightmap baking process
    // This is a placeholder
}

void LightingWindow::GenerateLightProbes() {
    Core::Log::Info("Generating light probes...");
    // In a full implementation, would generate light probe grid
    // This is a placeholder
}

} // namespace UI
} // namespace Engine
