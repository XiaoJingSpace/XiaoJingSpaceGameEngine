#include "AnimationCurveEditor.h"
#include "../../Asset/AnimationClip.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

AnimationCurveEditor::AnimationCurveEditor() {
}

bool AnimationCurveEditor::Render(Asset::AnimationCurve<float>& curve, const std::string& propertyPath, const ImVec2& size) {
    bool modified = false;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw grid
    int numTimeLines = 10;
    int numValueLines = 10;
    ImU32 gridColor = IM_COL32(60, 60, 60, 255);
    
    for (int i = 0; i <= numTimeLines; ++i) {
        float y = canvasPos.y + (canvasSize.y / numTimeLines) * i;
        drawList->AddLine(ImVec2(canvasPos.x, y), ImVec2(canvasPos.x + canvasSize.x, y), gridColor);
    }
    
    for (int i = 0; i <= numValueLines; ++i) {
        float x = canvasPos.x + (canvasSize.x / numValueLines) * i;
        drawList->AddLine(ImVec2(x, canvasPos.y), ImVec2(x, canvasPos.y + canvasSize.y), gridColor);
    }
    
    // Draw curve
    DrawCurve(curve, canvasPos, canvasSize, ImVec4(1.0f, 1.0f, 0.0f, 1.0f));
    
    // Draw keyframes
    DrawKeyframes(curve, canvasPos, canvasSize);
    
    // Handle interaction
    if (HandleKeyframeInteraction(curve, canvasPos, canvasSize)) {
        modified = true;
    }
    
    // Update cursor position for next widget
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x, 
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y));
    
    return modified;
}

ImVec2 AnimationCurveEditor::TimeValueToScreen(float time, float value, const ImVec2& canvasPos, const ImVec2& canvasSize) {
    float normalizedTime = (time - minTime_) / (maxTime_ - minTime_);
    float normalizedValue = (value - minValue_) / (maxValue_ - minValue_);
    
    float x = canvasPos.x + normalizedTime * canvasSize.x;
    float y = canvasPos.y + (1.0f - normalizedValue) * canvasSize.y; // Flip Y
    
    return ImVec2(x, y);
}

void AnimationCurveEditor::ScreenToTimeValue(const ImVec2& screenPos, const ImVec2& canvasPos, const ImVec2& canvasSize,
                                            float& time, float& value) {
    float normalizedX = (screenPos.x - canvasPos.x) / canvasSize.x;
    float normalizedY = 1.0f - (screenPos.y - canvasPos.y) / canvasSize.y; // Flip Y
    
    time = minTime_ + normalizedX * (maxTime_ - minTime_);
    value = minValue_ + normalizedY * (maxValue_ - minValue_);
}

void AnimationCurveEditor::DrawCurve(const Asset::AnimationCurve<float>& curve, const ImVec2& canvasPos, const ImVec2& canvasSize,
                                     const ImVec4& color) {
    if (curve.keys.empty()) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImU32 curveColor = IM_COL32(
        static_cast<int>(color.x * 255),
        static_cast<int>(color.y * 255),
        static_cast<int>(color.z * 255),
        static_cast<int>(color.w * 255)
    );
    
    // Draw curve segments between keyframes
    for (size_t i = 0; i < curve.keys.size() - 1; ++i) {
        const auto& k0 = curve.keys[i];
        const auto& k1 = curve.keys[i + 1];
        
        // Draw line segments (simplified - full implementation would use bezier interpolation)
        ImVec2 p0 = TimeValueToScreen(k0.time, k0.value, canvasPos, canvasSize);
        ImVec2 p1 = TimeValueToScreen(k1.time, k1.value, canvasPos, canvasSize);
        
        drawList->AddLine(p0, p1, curveColor, 2.0f);
    }
}

void AnimationCurveEditor::DrawKeyframes(Asset::AnimationCurve<float>& curve, const ImVec2& canvasPos, const ImVec2& canvasSize) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    for (size_t i = 0; i < curve.keys.size(); ++i) {
        const auto& key = curve.keys[i];
        ImVec2 screenPos = TimeValueToScreen(key.time, key.value, canvasPos, canvasSize);
        
        bool isSelected = std::find(selectedKeyframes_.begin(), selectedKeyframes_.end(), i) != selectedKeyframes_.end();
        ImU32 color = isSelected ? IM_COL32(255, 255, 0, 255) : IM_COL32(255, 255, 255, 255);
        
        drawList->AddCircleFilled(screenPos, 5.0f, color);
    }
}

bool AnimationCurveEditor::HandleKeyframeInteraction(Asset::AnimationCurve<float>& curve, const ImVec2& canvasPos, const ImVec2& canvasSize) {
    ImGuiIO& io = ImGui::GetIO();
    bool modified = false;
    
    // Check if mouse is over canvas
    ImVec2 mousePos = io.MousePos;
    if (mousePos.x < canvasPos.x || mousePos.x > canvasPos.x + canvasSize.x ||
        mousePos.y < canvasPos.y || mousePos.y > canvasPos.y + canvasSize.y) {
        return false;
    }
    
    // Check for keyframe clicks
    if (io.MouseDown[0]) {
        float clickTime, clickValue;
        ScreenToTimeValue(mousePos, canvasPos, canvasSize, clickTime, clickValue);
        
        // Find closest keyframe
        float minDist = 10.0f; // 10 pixel tolerance
        size_t closestKeyframe = SIZE_MAX;
        
        for (size_t i = 0; i < curve.keys.size(); ++i) {
            ImVec2 keyPos = TimeValueToScreen(curve.keys[i].time, curve.keys[i].value, canvasPos, canvasSize);
            float dist = std::sqrt((mousePos.x - keyPos.x) * (mousePos.x - keyPos.x) +
                                  (mousePos.y - keyPos.y) * (mousePos.y - keyPos.y));
            if (dist < minDist) {
                minDist = dist;
                closestKeyframe = i;
            }
        }
        
        if (closestKeyframe != SIZE_MAX && !isDragging_) {
            isDragging_ = true;
            draggedKeyframe_ = closestKeyframe;
            
            // Select keyframe
            if (!io.KeyCtrl) {
                selectedKeyframes_.clear();
            }
            if (std::find(selectedKeyframes_.begin(), selectedKeyframes_.end(), closestKeyframe) == selectedKeyframes_.end()) {
                selectedKeyframes_.push_back(closestKeyframe);
            }
        }
    }
    
    // Handle dragging
    if (isDragging_ && io.MouseDown[0] && draggedKeyframe_ != SIZE_MAX) {
        float newTime, newValue;
        ScreenToTimeValue(mousePos, canvasPos, canvasSize, newTime, newValue);
        
        // Update keyframe
        curve.keys[draggedKeyframe_].time = newTime;
        curve.keys[draggedKeyframe_].value = newValue;
        
        // Sort keyframes by time
        std::sort(curve.keys.begin(), curve.keys.end(),
                 [](const auto& a, const auto& b) { return a.time < b.time; });
        
        modified = true;
    }
    
    if (!io.MouseDown[0]) {
        isDragging_ = false;
        draggedKeyframe_ = SIZE_MAX;
    }
    
    return modified;
}

} // namespace UI
} // namespace Engine
