#include "Toolbar.h"
#include <imgui.h>
#include <functional>

namespace Engine {
namespace UI {

Toolbar::Toolbar() {
}

void Toolbar::Render() {
    // Toolbar height
    float toolbarHeight = 30.0f;
    ImGui::SetNextWindowSize(ImVec2(ImGui::GetIO().DisplaySize.x, toolbarHeight), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
    
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | 
                             ImGuiWindowFlags_NoResize | 
                             ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoScrollWithMouse;
    
    if (ImGui::Begin("Toolbar", nullptr, flags)) {
        // Playback controls
        RenderPlaybackControls();
        
        ImGui::SameLine();
        ImGui::Separator();
        ImGui::SameLine();
        
        // Layer selector
        RenderLayerSelector();
        
        ImGui::SameLine();
        ImGui::Separator();
        ImGui::SameLine();
        
        // Layout selector
        RenderLayoutSelector();
    }
    
    ImGui::End();
}

void Toolbar::RenderPlaybackControls() {
    // Play button
    if (isPlaying_ && !isPaused_) {
        // Pause button (shown when playing)
        if (ImGui::Button("⏸")) {
            isPaused_ = true;
            if (onPause_) onPause_();
        }
    } else {
        // Play button
        if (ImGui::Button("▶")) {
            if (isPaused_) {
                isPaused_ = false;
            } else {
                isPlaying_ = true;
                isPaused_ = false;
            }
            if (onPlay_) onPlay_();
        }
    }
    
    ImGui::SameLine();
    
    // Stop button
    if (ImGui::Button("⏹")) {
        isPlaying_ = false;
        isPaused_ = false;
        if (onStop_) onStop_();
    }
    
    ImGui::SameLine();
    
    // Step button
    if (ImGui::Button("⏭")) {
        if (onStep_) onStep_();
    }
}

void Toolbar::RenderLayerSelector() {
    const char* layers[] = {"Everything", "Default", "UI", "Ignore Raycast"};
    static int currentLayer = 0;
    
    if (ImGui::BeginCombo("##Layer", layers[currentLayer])) {
        for (int i = 0; i < IM_ARRAYSIZE(layers); ++i) {
            bool isSelected = (currentLayer == i);
            if (ImGui::Selectable(layers[i], isSelected)) {
                currentLayer = i;
            }
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

void Toolbar::RenderLayoutSelector() {
    const char* layouts[] = {"Default", "Tall", "Wide", "2 by 3"};
    static int currentLayout = 0;
    
    if (ImGui::BeginCombo("##Layout", layouts[currentLayout])) {
        for (int i = 0; i < IM_ARRAYSIZE(layouts); ++i) {
            bool isSelected = (currentLayout == i);
            if (ImGui::Selectable(layouts[i], isSelected)) {
                currentLayout = i;
                // TODO: Apply layout
            }
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

} // namespace UI
} // namespace Engine
