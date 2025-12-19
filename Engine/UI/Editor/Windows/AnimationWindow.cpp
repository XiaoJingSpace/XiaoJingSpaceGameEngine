#include "AnimationWindow.h"
#include "../AnimationCurveEditor.h"
#include "../../../Asset/AnimationClip.h"
#include "../../../Asset/AssetManager.h"
#include "../../../Asset/AssetDatabase.h"
#include "../../EditorUtility.h"
#include "../../../Core/Log.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

AnimationWindow::AnimationWindow() {
    SetTitle("Animation");
    SetSize(800, 600);
}

void AnimationWindow::OnEnable() {
    // Initialize animation window
    currentClip_ = nullptr;
    isPlaying_ = false;
    isPaused_ = false;
    previewTime_ = 0.0f;
    previewSpeed_ = 1.0f;
    selectedKeyframes_.clear();
    selectedPropertyPath_.clear();
    selectedPropertyName_.clear();
}

void AnimationWindow::OnDisable() {
    // Stop animation preview
    isPlaying_ = false;
    isPaused_ = false;
}

void AnimationWindow::OnGUI() {
    // Check for selected asset (simplified - in full implementation would use asset selection system)
    // For now, allow manual selection via button
    if (!currentClip_) {
        ImGui::Text("No animation clip selected");
        if (ImGui::Button("Select Animation Clip...")) {
            // In full implementation, would open asset picker
            // For now, this is a placeholder
        }
        ImGui::Text("Or select an AnimationClip asset in the Project panel");
        return;
    }
    
    // Update preview time if playing
    if (isPlaying_ && !isPaused_) {
        ImGuiIO& io = ImGui::GetIO();
        previewTime_ += io.DeltaTime * previewSpeed_;
        if (currentClip_ && previewTime_ > currentClip_->GetLength()) {
            if (currentClip_->IsLooping()) {
                previewTime_ = std::fmod(previewTime_, currentClip_->GetLength());
            } else {
                previewTime_ = currentClip_->GetLength();
                isPlaying_ = false;
            }
        }
    }
    
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Main content area
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Property list (left panel)
    ImGui::BeginChild("PropertyList", ImVec2(200, contentSize.y), true);
    RenderPropertyList();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Curve editor (center panel)
    ImGui::BeginChild("CurveEditor", ImVec2(contentSize.x - 410, contentSize.y), true);
    RenderCurveEditor();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Keyframe properties (right panel)
    ImGui::BeginChild("KeyframeProperties", ImVec2(200, contentSize.y), true);
    RenderKeyframeProperties();
    ImGui::EndChild();
    
    // Animation preview controls
    RenderAnimationPreview();
}

void AnimationWindow::RenderToolbar() {
    // Play/Pause/Stop buttons
    if (ImGui::Button(isPlaying_ ? "Pause" : "Play")) {
        isPlaying_ = !isPlaying_;
        isPaused_ = !isPlaying_;
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Stop")) {
        isPlaying_ = false;
        isPaused_ = false;
        previewTime_ = 0.0f;
    }
    ImGui::SameLine();
    
    // Time control
    ImGui::Text("Time: %.2f", previewTime_);
    ImGui::SameLine();
    
    // Speed control
    ImGui::Text("Speed:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::DragFloat("##Speed", &previewSpeed_, 0.1f, 0.1f, 10.0f);
    
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // Frame rate
    ImGui::Text("Frame Rate:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    float frameRate = currentClip_ ? currentClip_->GetFrameRate() : 60.0f;
    if (ImGui::DragFloat("##FrameRate", &frameRate, 1.0f, 1.0f, 120.0f)) {
        if (currentClip_) {
            currentClip_->SetFrameRate(frameRate);
        }
    }
    
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // Tangent mode selector
    ImGui::Text("Tangent:");
    ImGui::SameLine();
    const char* tangentModes[] = { "Auto", "Linear", "Constant", "Free", "Clamped Auto" };
    int currentMode = static_cast<int>(tangentMode_);
    if (ImGui::Combo("##TangentMode", &currentMode, tangentModes, IM_ARRAYSIZE(tangentModes))) {
        tangentMode_ = static_cast<TangentMode>(currentMode);
        // Apply to selected keyframes
        for (const auto& sel : selectedKeyframes_) {
            SetTangentMode(sel.first, sel.second, tangentMode_);
        }
    }
    
    ImGui::SameLine();
    ImGui::Checkbox("Show Tangents", &showTangents_);
}

void AnimationWindow::RenderPropertyList() {
    if (!currentClip_) return;
    
    ImGui::Text("Properties");
    ImGui::Separator();
    
    // List all animated properties from the clip
    
    // Position curves
    auto positionPaths = currentClip_->GetAllPositionCurvePaths();
    if (!positionPaths.empty()) {
        ImGui::Text("Position Curves");
        ImGui::Indent();
        for (const auto& path : positionPaths) {
            std::string displayName = path.empty() ? "Root" : path;
            std::string propId = "Position:" + path;
            bool isSelected = (selectedPropertyPath_ == path && selectedPropertyName_ == "Position");
            
            if (ImGui::Selectable(displayName.c_str(), isSelected)) {
                selectedPropertyPath_ = path;
                selectedPropertyName_ = "Position";
            }
            
            // Show sub-properties (x, y, z)
            if (isSelected) {
                ImGui::Indent();
                if (ImGui::Selectable("  X", selectedPropertyPath_ == path && selectedPropertyName_ == "Position.x")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Position.x";
                }
                if (ImGui::Selectable("  Y", selectedPropertyPath_ == path && selectedPropertyName_ == "Position.y")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Position.y";
                }
                if (ImGui::Selectable("  Z", selectedPropertyPath_ == path && selectedPropertyName_ == "Position.z")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Position.z";
                }
                ImGui::Unindent();
            }
        }
        ImGui::Unindent();
    }
    
    // Rotation curves
    auto rotationPaths = currentClip_->GetAllRotationCurvePaths();
    if (!rotationPaths.empty()) {
        ImGui::Text("Rotation Curves");
        ImGui::Indent();
        for (const auto& path : rotationPaths) {
            std::string displayName = path.empty() ? "Root" : path;
            std::string propId = "Rotation:" + path;
            bool isSelected = (selectedPropertyPath_ == path && selectedPropertyName_ == "Rotation");
            
            if (ImGui::Selectable(displayName.c_str(), isSelected)) {
                selectedPropertyPath_ = path;
                selectedPropertyName_ = "Rotation";
            }
            
            // Show sub-properties (x, y, z, w)
            if (isSelected) {
                ImGui::Indent();
                if (ImGui::Selectable("  X", selectedPropertyPath_ == path && selectedPropertyName_ == "Rotation.x")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Rotation.x";
                }
                if (ImGui::Selectable("  Y", selectedPropertyPath_ == path && selectedPropertyName_ == "Rotation.y")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Rotation.y";
                }
                if (ImGui::Selectable("  Z", selectedPropertyPath_ == path && selectedPropertyName_ == "Rotation.z")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Rotation.z";
                }
                if (ImGui::Selectable("  W", selectedPropertyPath_ == path && selectedPropertyName_ == "Rotation.w")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Rotation.w";
                }
                ImGui::Unindent();
            }
        }
        ImGui::Unindent();
    }
    
    // Scale curves
    auto scalePaths = currentClip_->GetAllScaleCurvePaths();
    if (!scalePaths.empty()) {
        ImGui::Text("Scale Curves");
        ImGui::Indent();
        for (const auto& path : scalePaths) {
            std::string displayName = path.empty() ? "Root" : path;
            std::string propId = "Scale:" + path;
            bool isSelected = (selectedPropertyPath_ == path && selectedPropertyName_ == "Scale");
            
            if (ImGui::Selectable(displayName.c_str(), isSelected)) {
                selectedPropertyPath_ = path;
                selectedPropertyName_ = "Scale";
            }
            
            // Show sub-properties (x, y, z)
            if (isSelected) {
                ImGui::Indent();
                if (ImGui::Selectable("  X", selectedPropertyPath_ == path && selectedPropertyName_ == "Scale.x")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Scale.x";
                }
                if (ImGui::Selectable("  Y", selectedPropertyPath_ == path && selectedPropertyName_ == "Scale.y")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Scale.y";
                }
                if (ImGui::Selectable("  Z", selectedPropertyPath_ == path && selectedPropertyName_ == "Scale.z")) {
                    selectedPropertyPath_ = path;
                    selectedPropertyName_ = "Scale.z";
                }
                ImGui::Unindent();
            }
        }
        ImGui::Unindent();
    }
    
    // Float curves (custom properties)
    auto floatCurvePaths = currentClip_->GetAllFloatCurvePaths();
    if (!floatCurvePaths.empty()) {
        ImGui::Text("Custom Properties");
        ImGui::Indent();
        for (const auto& [path, propertyName] : floatCurvePaths) {
            std::string displayPath = path.empty() ? "Root" : path;
            std::string fullName = displayPath + "/" + propertyName;
            bool isSelected = (selectedPropertyPath_ == path && selectedPropertyName_ == propertyName);
            
            if (ImGui::Selectable(fullName.c_str(), isSelected)) {
                selectedPropertyPath_ = path;
                selectedPropertyName_ = propertyName;
            }
        }
        ImGui::Unindent();
    } else {
        ImGui::Text("Custom Properties");
        ImGui::Indent();
        ImGui::TextDisabled("(No custom properties)");
        ImGui::Unindent();
    }
    
    // Context menu for adding properties
    if (ImGui::BeginPopupContextWindow("PropertyListContext")) {
        if (ImGui::MenuItem("Add Property...")) {
            // In full implementation, would show property picker
            Core::Log::Info("Add Property menu clicked");
        }
        ImGui::EndPopup();
    }
}

void AnimationWindow::RenderCurveEditor() {
    if (!currentClip_) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw grid
    // Draw time axis (horizontal lines)
    int numTimeLines = 10;
    for (int i = 0; i <= numTimeLines; ++i) {
        float y = canvasPos.y + (canvasSize.y / numTimeLines) * i;
        ImU32 gridColor = IM_COL32(60, 60, 60, 255);
        drawList->AddLine(ImVec2(canvasPos.x, y), ImVec2(canvasPos.x + canvasSize.x, y), gridColor);
    }
    
    // Draw value axis (vertical lines)
    int numValueLines = 10;
    for (int i = 0; i <= numValueLines; ++i) {
        float x = canvasPos.x + (canvasSize.x / numValueLines) * i;
        ImU32 gridColor = IM_COL32(60, 60, 60, 255);
        drawList->AddLine(ImVec2(x, canvasPos.y), ImVec2(x, canvasPos.y + canvasSize.y), gridColor);
    }
    
    // Draw time axis labels
    float clipLength = currentClip_->GetLength();
    for (int i = 0; i <= numValueLines; ++i) {
        float normalizedX = static_cast<float>(i) / numValueLines;
        float time = timeOffset_ + normalizedX * timeRange_;
        char timeLabel[32];
        snprintf(timeLabel, sizeof(timeLabel), "%.2f", time);
        float x = canvasPos.x + (canvasSize.x / numValueLines) * i;
        drawList->AddText(ImVec2(x + 2, canvasPos.y + canvasSize.y - 20), IM_COL32(200, 200, 200, 255), timeLabel);
    }
    
    // Draw value axis labels
    for (int i = 0; i <= numTimeLines; ++i) {
        float normalizedY = 1.0f - (static_cast<float>(i) / numTimeLines);
        float value = valueOffset_ + normalizedY * valueRange_;
        char valueLabel[32];
        snprintf(valueLabel, sizeof(valueLabel), "%.2f", value);
        float y = canvasPos.y + (canvasSize.y / numTimeLines) * i;
        drawList->AddText(ImVec2(canvasPos.x + 2, y - 8), IM_COL32(200, 200, 200, 255), valueLabel);
    }
    
    // Draw playhead
    if (isPlaying_ || previewTime_ > 0.0f) {
        float normalizedTime = (previewTime_ - timeOffset_) / timeRange_;
        if (normalizedTime >= 0.0f && normalizedTime <= 1.0f) {
            float playheadX = canvasPos.x + normalizedTime * canvasSize.x;
            drawList->AddLine(ImVec2(playheadX, canvasPos.y), ImVec2(playheadX, canvasPos.y + canvasSize.y), 
                            IM_COL32(255, 255, 0, 255), 2.0f);
        }
    }
    
    // Draw selected property curve
    if (!selectedPropertyName_.empty()) {
        // Handle Vector3d curves (Position, Scale) - extract component
        if (selectedPropertyName_.find("Position.x") != std::string::npos || 
            selectedPropertyName_.find("Position.y") != std::string::npos || 
            selectedPropertyName_.find("Position.z") != std::string::npos ||
            selectedPropertyName_.find("Scale.x") != std::string::npos || 
            selectedPropertyName_.find("Scale.y") != std::string::npos || 
            selectedPropertyName_.find("Scale.z") != std::string::npos) {
            // For Vector3d curves, we need to extract the component
            Asset::AnimationCurve<float> componentCurve;
            if (selectedPropertyName_.find("Position") != std::string::npos) {
                auto& posCurve = currentClip_->GetPositionCurve(selectedPropertyPath_);
                // Extract component from Vector3d curve
                for (const auto& key : posCurve.keys) {
                    Asset::AnimationCurve<float>::Keyframe compKey;
                    compKey.time = key.time;
                    if (selectedPropertyName_.find(".x") != std::string::npos) {
                        compKey.value = static_cast<float>(key.value.x);
                        compKey.inTangent = static_cast<float>(key.inTangent.x);
                        compKey.outTangent = static_cast<float>(key.outTangent.x);
                    } else if (selectedPropertyName_.find(".y") != std::string::npos) {
                        compKey.value = static_cast<float>(key.value.y);
                        compKey.inTangent = static_cast<float>(key.inTangent.y);
                        compKey.outTangent = static_cast<float>(key.outTangent.y);
                    } else {
                        compKey.value = static_cast<float>(key.value.z);
                        compKey.inTangent = static_cast<float>(key.inTangent.z);
                        compKey.outTangent = static_cast<float>(key.outTangent.z);
                    }
                    compKey.tangentMode = key.tangentMode;
                    componentCurve.keys.push_back(compKey);
                }
            } else if (selectedPropertyName_.find("Scale") != std::string::npos) {
                auto& scaleCurve = currentClip_->GetScaleCurve(selectedPropertyPath_);
                for (const auto& key : scaleCurve.keys) {
                    Asset::AnimationCurve<float>::Keyframe compKey;
                    compKey.time = key.time;
                    if (selectedPropertyName_.find(".x") != std::string::npos) {
                        compKey.value = static_cast<float>(key.value.x);
                        compKey.inTangent = static_cast<float>(key.inTangent.x);
                        compKey.outTangent = static_cast<float>(key.outTangent.x);
                    } else if (selectedPropertyName_.find(".y") != std::string::npos) {
                        compKey.value = static_cast<float>(key.value.y);
                        compKey.inTangent = static_cast<float>(key.inTangent.y);
                        compKey.outTangent = static_cast<float>(key.outTangent.y);
                    } else {
                        compKey.value = static_cast<float>(key.value.z);
                        compKey.inTangent = static_cast<float>(key.inTangent.z);
                        compKey.outTangent = static_cast<float>(key.outTangent.z);
                    }
                    compKey.tangentMode = key.tangentMode;
                    componentCurve.keys.push_back(compKey);
                }
            }
            
            if (!componentCurve.keys.empty()) {
                ImVec4 curveColor(1.0f, 1.0f, 0.0f, 1.0f);
                DrawCurve(selectedPropertyName_, componentCurve, curveColor);
                // Handle interaction for all keyframes
                for (size_t i = 0; i < componentCurve.keys.size(); ++i) {
                    HandleKeyframeInteraction(selectedPropertyName_, i);
                    if (showTangents_) {
                        HandleTangentInteraction(selectedPropertyName_, i);
                    }
                }
            }
        } else if (selectedPropertyName_.find("Rotation") != std::string::npos) {
            // Handle Quaternion curves - extract component
            auto& rotCurve = currentClip_->GetRotationCurve(selectedPropertyPath_);
            Asset::AnimationCurve<float> componentCurve;
            for (const auto& key : rotCurve.keys) {
                Asset::AnimationCurve<float>::Keyframe compKey;
                compKey.time = key.time;
                if (selectedPropertyName_.find(".x") != std::string::npos) {
                    compKey.value = static_cast<float>(key.value.x);
                    compKey.inTangent = static_cast<float>(key.inTangent.x);
                    compKey.outTangent = static_cast<float>(key.outTangent.x);
                } else if (selectedPropertyName_.find(".y") != std::string::npos) {
                    compKey.value = static_cast<float>(key.value.y);
                    compKey.inTangent = static_cast<float>(key.inTangent.y);
                    compKey.outTangent = static_cast<float>(key.outTangent.y);
                } else if (selectedPropertyName_.find(".z") != std::string::npos) {
                    compKey.value = static_cast<float>(key.value.z);
                    compKey.inTangent = static_cast<float>(key.inTangent.z);
                    compKey.outTangent = static_cast<float>(key.outTangent.z);
                } else {
                    compKey.value = static_cast<float>(key.value.w);
                    compKey.inTangent = static_cast<float>(key.inTangent.w);
                    compKey.outTangent = static_cast<float>(key.outTangent.w);
                }
                compKey.tangentMode = key.tangentMode;
                componentCurve.keys.push_back(compKey);
            }
            
            if (!componentCurve.keys.empty()) {
                ImVec4 curveColor(0.0f, 1.0f, 1.0f, 1.0f);
                DrawCurve(selectedPropertyName_, componentCurve, curveColor);
                // Handle interaction for all keyframes
                for (size_t i = 0; i < componentCurve.keys.size(); ++i) {
                    HandleKeyframeInteraction(selectedPropertyName_, i);
                    if (showTangents_) {
                        HandleTangentInteraction(selectedPropertyName_, i);
                    }
                }
            }
        } else {
            // Handle float curves directly
            Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(selectedPropertyPath_, selectedPropertyName_);
            if (!curve.keys.empty()) {
                ImVec4 curveColor(0.0f, 1.0f, 0.0f, 1.0f);
                DrawCurve(selectedPropertyName_, curve, curveColor);
                // Handle interaction for all keyframes
                for (size_t i = 0; i < curve.keys.size(); ++i) {
                    HandleKeyframeInteraction(selectedPropertyName_, i);
                    if (showTangents_) {
                        HandleTangentInteraction(selectedPropertyName_, i);
                    }
                }
            }
        }
    }
    
    // Handle mouse interaction for adding keyframes
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mousePos = io.MousePos;
    
    // Check if mouse is within canvas bounds
    bool mouseInCanvas = mousePos.x >= canvasPos.x && mousePos.x <= canvasPos.x + canvasSize.x &&
                         mousePos.y >= canvasPos.y && mousePos.y <= canvasPos.y + canvasSize.y;
    
    if (mouseInCanvas && ImGui::IsWindowHovered() && ImGui::IsMouseClicked(1)) { // Right click to add keyframe
        float normalizedX = (mousePos.x - canvasPos.x) / canvasSize.x;
        float normalizedY = 1.0f - (mousePos.y - canvasPos.y) / canvasSize.y;
        float time = timeOffset_ + normalizedX * timeRange_;
        float value = valueOffset_ + normalizedY * valueRange_;
        
        // Add keyframe to selected property
        if (!selectedPropertyName_.empty()) {
            AddKeyframe(selectedPropertyName_, time, value);
        }
    }
    
    // Handle panning with middle mouse button
    if (mouseInCanvas && ImGui::IsMouseDragging(2)) { // Middle mouse button
        ImVec2 delta = io.MouseDelta;
        timeOffset_ -= delta.x / canvasSize.x * timeRange_;
        valueOffset_ += delta.y / canvasSize.y * valueRange_;
    }
    
    // Handle zoom with mouse wheel
    if (mouseInCanvas && io.MouseWheel != 0.0f) {
        float zoomFactor = 1.0f + io.MouseWheel * 0.1f;
        timeRange_ *= zoomFactor;
        valueRange_ *= zoomFactor;
        timeRange_ = std::max(0.1f, std::min(timeRange_, 100.0f));
        valueRange_ = std::max(0.1f, std::min(valueRange_, 100.0f));
    }
}

void AnimationWindow::RenderDopeSheet() {
    // Dope sheet view (keyframe timeline)
    // Placeholder for future implementation
}

void AnimationWindow::RenderAnimationPreview() {
    // Animation preview controls
    // Already handled in RenderToolbar
}

void AnimationWindow::RenderKeyframeProperties() {
    if (selectedKeyframes_.empty() || !currentClip_) {
        ImGui::Text("No keyframe selected");
        return;
    }
    
    ImGui::Text("Keyframe Properties");
    ImGui::Separator();
    
    // Show properties for first selected keyframe
    const auto& sel = selectedKeyframes_[0];
    // Use selectedPropertyPath_ and selectedPropertyName_ if available, otherwise use sel.first
    std::string propPath = selectedPropertyPath_.empty() ? sel.first : selectedPropertyPath_;
    std::string propName = selectedPropertyName_.empty() ? sel.first : selectedPropertyName_;
    Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(propPath, propName);
    
    if (sel.second < curve.keys.size()) {
        auto& keyframe = curve.keys[sel.second];
        
        // Time
        float time = keyframe.time;
        if (ImGui::DragFloat("Time", &time, 0.01f, 0.0f, currentClip_->GetLength())) {
            MoveKeyframe(sel.first, sel.second, time, keyframe.value);
        }
        
        // Value
        float value = keyframe.value;
        if (ImGui::DragFloat("Value", &value, 0.01f)) {
            MoveKeyframe(sel.first, sel.second, keyframe.time, value);
        }
        
        ImGui::Separator();
        
        // In Tangent
        float inTangent = keyframe.inTangent;
        if (ImGui::DragFloat("In Tangent", &inTangent, 0.01f)) {
            keyframe.inTangent = inTangent;
            UpdateTangents(sel.first, sel.second);
        }
        
        // Out Tangent
        float outTangent = keyframe.outTangent;
        if (ImGui::DragFloat("Out Tangent", &outTangent, 0.01f)) {
            keyframe.outTangent = outTangent;
            UpdateTangents(sel.first, sel.second);
        }
        
        ImGui::Separator();
        
        // Tangent mode buttons
        if (ImGui::Button("Auto")) {
            SetTangentMode(sel.first, sel.second, TangentMode::Auto);
        }
        ImGui::SameLine();
        if (ImGui::Button("Linear")) {
            SetTangentMode(sel.first, sel.second, TangentMode::Linear);
        }
        ImGui::SameLine();
        if (ImGui::Button("Constant")) {
            SetTangentMode(sel.first, sel.second, TangentMode::Constant);
        }
    }
}

void AnimationWindow::SetTangentMode(const std::string& propertyPath, size_t keyframeIndex, TangentMode mode) {
    if (!currentClip_) return;
    
    Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(propertyPath, propertyPath);
    if (keyframeIndex >= curve.keys.size()) return;
    
    auto& keyframe = curve.keys[keyframeIndex];
    
    switch (mode) {
        case TangentMode::Auto:
            // Calculate auto tangents
            UpdateTangents(propertyPath, keyframeIndex);
            break;
        case TangentMode::Linear:
            // Linear interpolation - tangents point to next/previous keyframe
            if (keyframeIndex > 0) {
                const auto& prev = curve.keys[keyframeIndex - 1];
                float dt = keyframe.time - prev.time;
                if (dt > 0.0f) {
                    keyframe.inTangent = (keyframe.value - prev.value) / dt;
                }
            }
            if (keyframeIndex < curve.keys.size() - 1) {
                const auto& next = curve.keys[keyframeIndex + 1];
                float dt = next.time - keyframe.time;
                if (dt > 0.0f) {
                    keyframe.outTangent = (next.value - keyframe.value) / dt;
                }
            }
            break;
        case TangentMode::Constant:
            // Constant - flat tangents
            keyframe.inTangent = 0.0f;
            keyframe.outTangent = 0.0f;
            break;
        case TangentMode::Free:
            // Free - user can edit manually (no change)
            break;
        case TangentMode::ClampedAuto:
            // Clamped auto - auto but clamped to prevent overshoot
            UpdateTangents(propertyPath, keyframeIndex);
            // Clamp tangents to prevent overshoot
            if (keyframeIndex > 0 && keyframeIndex < curve.keys.size() - 1) {
                const auto& prev = curve.keys[keyframeIndex - 1];
                const auto& next = curve.keys[keyframeIndex + 1];
                float dtIn = keyframe.time - prev.time;
                float dtOut = next.time - keyframe.time;
                if (dtIn > 0.0f && dtOut > 0.0f) {
                    float slopeIn = (keyframe.value - prev.value) / dtIn;
                    float slopeOut = (next.value - keyframe.value) / dtOut;
                    keyframe.inTangent = std::clamp(keyframe.inTangent, -slopeIn * 3.0f, slopeIn * 3.0f);
                    keyframe.outTangent = std::clamp(keyframe.outTangent, -slopeOut * 3.0f, slopeOut * 3.0f);
                }
            }
            break;
    }
    
    keyframe.tangentMode = static_cast<int>(mode);
}

void AnimationWindow::UpdateTangents(const std::string& propertyPath, size_t keyframeIndex) {
    if (!currentClip_) return;
    
    Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(propertyPath, propertyPath);
    if (keyframeIndex >= curve.keys.size()) return;
    
    auto& keyframe = curve.keys[keyframeIndex];
    
    // Calculate smooth tangents
    if (keyframeIndex > 0 && keyframeIndex < curve.keys.size() - 1) {
        const auto& prev = curve.keys[keyframeIndex - 1];
        const auto& next = curve.keys[keyframeIndex + 1];
        
        float dt1 = keyframe.time - prev.time;
        float dt2 = next.time - keyframe.time;
        
        if (dt1 > 0.0f && dt2 > 0.0f) {
            float m1 = (keyframe.value - prev.value) / dt1;
            float m2 = (next.value - keyframe.value) / dt2;
            
            // Weighted average for smooth tangents
            keyframe.inTangent = (m1 + m2) * 0.5f;
            keyframe.outTangent = (m1 + m2) * 0.5f;
        }
    } else if (keyframeIndex == 0 && curve.keys.size() > 1) {
        // First keyframe
        const auto& next = curve.keys[1];
        float dt = next.time - keyframe.time;
        if (dt > 0.0f) {
            keyframe.outTangent = (next.value - keyframe.value) / dt;
        }
    } else if (keyframeIndex == curve.keys.size() - 1 && curve.keys.size() > 1) {
        // Last keyframe
        const auto& prev = curve.keys[keyframeIndex - 1];
        float dt = keyframe.time - prev.time;
        if (dt > 0.0f) {
            keyframe.inTangent = (keyframe.value - prev.value) / dt;
        }
    }
}

void AnimationWindow::DrawCurve(const std::string& propertyPath, const Asset::AnimationCurve<float>& curve, const ImVec4& color) {
    if (!currentClip_ || curve.keys.empty()) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    ImU32 curveColor = IM_COL32(
        static_cast<int>(color.x * 255),
        static_cast<int>(color.y * 255),
        static_cast<int>(color.z * 255),
        static_cast<int>(color.w * 255)
    );
    
    // Convert time/value to screen coordinates
    auto TimeValueToScreen = [&](float time, float value) -> ImVec2 {
        float normalizedTime = (time - timeOffset_) / timeRange_;
        float normalizedValue = (value - valueOffset_) / valueRange_;
        float x = canvasPos.x + normalizedTime * canvasSize.x;
        float y = canvasPos.y + (1.0f - normalizedValue) * canvasSize.y; // Flip Y
        return ImVec2(x, y);
    };
    
    // Draw curve segments between keyframes with Bezier interpolation
    for (size_t i = 0; i < curve.keys.size() - 1; ++i) {
        const auto& k0 = curve.keys[i];
        const auto& k1 = curve.keys[i + 1];
        
        ImVec2 p0 = TimeValueToScreen(k0.time, k0.value);
        ImVec2 p1 = TimeValueToScreen(k1.time, k1.value);
        
        // Calculate tangent control points
        float dt = k1.time - k0.time;
        if (dt > 0.0f) {
            // Convert tangent from value space to screen space
            float tangentScale = dt / timeRange_ * canvasSize.x;
            float valueScale = valueRange_ / canvasSize.y;
            
            ImVec2 cp0(p0.x + tangentScale * 0.33f, p0.y - k0.outTangent * tangentScale * 0.33f * valueScale);
            ImVec2 cp1(p1.x - tangentScale * 0.33f, p1.y + k1.inTangent * tangentScale * 0.33f * valueScale);
            
            // Draw Bezier curve using multiple line segments
            const int segments = 32;
            std::vector<ImVec2> points;
            points.reserve(segments + 1);
            
            for (int j = 0; j <= segments; ++j) {
                float t = static_cast<float>(j) / static_cast<float>(segments);
                float t2 = t * t;
                float t3 = t2 * t;
                float mt = 1.0f - t;
                float mt2 = mt * mt;
                float mt3 = mt2 * mt;
                
                // Cubic Bezier: B(t) = (1-t)^3*P0 + 3*(1-t)^2*t*CP0 + 3*(1-t)*t^2*CP1 + t^3*P1
                float x = mt3 * p0.x + 3.0f * mt2 * t * cp0.x + 3.0f * mt * t2 * cp1.x + t3 * p1.x;
                float y = mt3 * p0.y + 3.0f * mt2 * t * cp0.y + 3.0f * mt * t2 * cp1.y + t3 * p1.y;
                points.push_back(ImVec2(x, y));
            }
            
            // Draw polyline
            for (size_t j = 0; j < points.size() - 1; ++j) {
                drawList->AddLine(points[j], points[j + 1], curveColor, 2.0f);
            }
        } else {
            // Fallback to straight line if dt is zero
            drawList->AddLine(p0, p1, curveColor, 2.0f);
        }
    }
    
    // Draw keyframes with tangent handles
    for (size_t i = 0; i < curve.keys.size(); ++i) {
        const auto& key = curve.keys[i];
        ImVec2 keyPos = TimeValueToScreen(key.time, key.value);
        
        bool isSelected = false;
        for (const auto& sel : selectedKeyframes_) {
            if (sel.first == propertyPath && sel.second == i) {
                isSelected = true;
                break;
            }
        }
        
        ImU32 keyColor = isSelected ? IM_COL32(255, 255, 0, 255) : curveColor;
        drawList->AddCircleFilled(keyPos, 6.0f, keyColor);
        drawList->AddCircle(keyPos, 6.0f, IM_COL32(255, 255, 255, 255), 0, 2.0f);
        
        // Draw tangent handles for selected keyframes
        if (isSelected) {
            float dt = timeRange_ / canvasSize.x;
            float valueScale = valueRange_ / canvasSize.y;
            
            // Out tangent
            if (i < curve.keys.size() - 1) {
                float tangentLen = 30.0f;
                ImVec2 tangentEnd(keyPos.x + tangentLen, keyPos.y - key.outTangent * tangentLen * valueScale);
                drawList->AddLine(keyPos, tangentEnd, IM_COL32(100, 200, 255, 255), 1.5f);
                drawList->AddCircleFilled(tangentEnd, 3.0f, IM_COL32(100, 200, 255, 255));
            }
            
            // In tangent
            if (i > 0) {
                float tangentLen = 30.0f;
                ImVec2 tangentEnd(keyPos.x - tangentLen, keyPos.y + key.inTangent * tangentLen * valueScale);
                drawList->AddLine(keyPos, tangentEnd, IM_COL32(255, 200, 100, 255), 1.5f);
                drawList->AddCircleFilled(tangentEnd, 3.0f, IM_COL32(255, 200, 100, 255));
            }
        }
    }
}

// Static variable to track dragging state
static bool s_isDraggingKeyframe = false;
static std::pair<std::string, size_t> s_draggingKeyframe = {"", 0};
static ImVec2 s_dragStartMousePos = ImVec2(0, 0);
static float s_dragStartTime = 0.0f;
static float s_dragStartValue = 0.0f;

void AnimationWindow::HandleKeyframeInteraction(const std::string& propertyPath, size_t keyframeIndex) {
    if (!currentClip_) return;
    
    // Get float curve for this property
    Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(propertyPath, propertyPath);
    
    if (keyframeIndex >= curve.keys.size()) return;
    
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    // Convert keyframe to screen position
    auto TimeValueToScreen = [&](float time, float value) -> ImVec2 {
        float normalizedTime = (time - timeOffset_) / timeRange_;
        float normalizedValue = (value - valueOffset_) / valueRange_;
        float x = canvasPos.x + normalizedTime * canvasSize.x;
        float y = canvasPos.y + (1.0f - normalizedValue) * canvasSize.y;
        return ImVec2(x, y);
    };
    
    const auto& keyframe = curve.keys[keyframeIndex];
    ImVec2 keyPos = TimeValueToScreen(keyframe.time, keyframe.value);
    ImVec2 mousePos = io.MousePos;
    
    // Check if mouse is over keyframe
    float dist = std::sqrt((mousePos.x - keyPos.x) * (mousePos.x - keyPos.x) + 
                          (mousePos.y - keyPos.y) * (mousePos.y - keyPos.y));
    
    bool isHovered = dist < 10.0f; // 10 pixel tolerance
    
    if (isHovered) {
        // Select keyframe on click
        if (io.MouseClicked[0]) {
            if (!io.KeyCtrl && !io.KeyShift) {
                selectedKeyframes_.clear();
            }
            // Check if already selected
            bool alreadySelected = false;
            for (const auto& sel : selectedKeyframes_) {
                if (sel.first == propertyPath && sel.second == keyframeIndex) {
                    alreadySelected = true;
                    break;
                }
            }
            if (!alreadySelected) {
                selectedKeyframes_.push_back({propertyPath, keyframeIndex});
            }
            // Start dragging
            s_isDraggingKeyframe = true;
            s_draggingKeyframe = {propertyPath, keyframeIndex};
            s_dragStartMousePos = mousePos;
            s_dragStartTime = keyframe.time;
            s_dragStartValue = keyframe.value;
        }
        
        // Delete keyframe on Delete key
        if (io.KeysDown[ImGuiKey_Delete]) {
            DeleteKeyframe(propertyPath, keyframeIndex);
            return;
        }
    }
    
    // Handle dragging
    if (s_isDraggingKeyframe && s_draggingKeyframe.first == propertyPath && 
        s_draggingKeyframe.second == keyframeIndex && io.MouseDown[0]) {
        // Calculate delta from drag start
        ImVec2 mouseDelta = ImVec2(mousePos.x - s_dragStartMousePos.x, mousePos.y - s_dragStartMousePos.y);
        
        // Convert mouse delta to time/value delta
        float timeDelta = (mouseDelta.x / canvasSize.x) * timeRange_;
        float valueDelta = -(mouseDelta.y / canvasSize.y) * valueRange_; // Flip Y
        
        // Calculate new time and value
        float newTime = s_dragStartTime + timeDelta;
        float newValue = s_dragStartValue + valueDelta;
        
        // Clamp time to valid range
        newTime = std::max(0.0f, std::min(newTime, currentClip_->GetLength()));
        
        // Move this keyframe
        MoveKeyframe(propertyPath, keyframeIndex, newTime, newValue);
        
        // Update drag start values for continuous dragging
        s_dragStartTime = newTime;
        s_dragStartValue = newValue;
        s_dragStartMousePos = mousePos;
    }
    
    // Stop dragging when mouse is released
    if (!io.MouseDown[0]) {
        s_isDraggingKeyframe = false;
    }
}

void AnimationWindow::AddKeyframe(const std::string& propertyPath, float time, float value) {
    if (!currentClip_) return;
    
    // Get or create float curve for this property
    Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(propertyPath, propertyPath);
    
    // Create new keyframe
    Asset::AnimationCurve<float>::Keyframe keyframe;
    keyframe.time = time;
    keyframe.value = value;
    keyframe.inTangent = 0.0f;
    keyframe.outTangent = 0.0f;
    keyframe.tangentMode = 0; // Auto tangent
    
    // Insert keyframe maintaining sorted order by time
    auto it = std::lower_bound(curve.keys.begin(), curve.keys.end(), keyframe,
        [](const Asset::AnimationCurve<float>::Keyframe& a, const Asset::AnimationCurve<float>::Keyframe& b) {
            return a.time < b.time;
        });
    
    curve.keys.insert(it, keyframe);
    
    // Update clip length if needed
    if (time > currentClip_->GetLength()) {
        currentClip_->SetLength(time);
    }
    
    Core::Log::InfoFmt("Added keyframe at time %.2f with value %.2f for property %s", time, value, propertyPath.c_str());
}

void AnimationWindow::DeleteKeyframe(const std::string& propertyPath, size_t keyframeIndex) {
    if (!currentClip_) return;
    
    // Get float curve for this property
    Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(propertyPath, propertyPath);
    
    if (keyframeIndex < curve.keys.size()) {
        curve.keys.erase(curve.keys.begin() + keyframeIndex);
        
        // Remove from selected keyframes
        selectedKeyframes_.erase(
            std::remove_if(selectedKeyframes_.begin(), selectedKeyframes_.end(),
                [&](const std::pair<std::string, size_t>& sel) {
                    return sel.first == propertyPath && sel.second == keyframeIndex;
                }),
            selectedKeyframes_.end()
        );
        
        // Update indices for remaining selected keyframes
        for (auto& sel : selectedKeyframes_) {
            if (sel.first == propertyPath && sel.second > keyframeIndex) {
                sel.second--;
            }
        }
        
        Core::Log::InfoFmt("Deleted keyframe %zu for property %s", keyframeIndex, propertyPath.c_str());
    }
}

void AnimationWindow::MoveKeyframe(const std::string& propertyPath, size_t keyframeIndex, float newTime, float newValue) {
    if (!currentClip_) return;
    
    // Get float curve for this property
    Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(propertyPath, propertyPath);
    
    if (keyframeIndex < curve.keys.size()) {
        auto& keyframe = curve.keys[keyframeIndex];
        keyframe.time = newTime;
        keyframe.value = newValue;
        
        // Re-sort keyframes by time
        std::sort(curve.keys.begin(), curve.keys.end(),
            [](const Asset::AnimationCurve<float>::Keyframe& a, const Asset::AnimationCurve<float>::Keyframe& b) {
                return a.time < b.time;
            });
        
        // Update clip length if needed
        if (newTime > currentClip_->GetLength()) {
            currentClip_->SetLength(newTime);
        }
        
        Core::Log::InfoFmt("Moved keyframe %zu to time %.2f with value %.2f for property %s", 
                          keyframeIndex, newTime, newValue, propertyPath.c_str());
    }
}

void AnimationWindow::HandleTangentInteraction(const std::string& propertyPath, size_t keyframeIndex) {
    if (!currentClip_) return;
    
    Asset::AnimationCurve<float>& curve = currentClip_->GetFloatCurve(propertyPath, propertyPath);
    if (keyframeIndex >= curve.keys.size()) return;
    
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    auto& keyframe = curve.keys[keyframeIndex];
    
    // Check if this keyframe is selected
    bool isSelected = false;
    for (const auto& sel : selectedKeyframes_) {
        if (sel.first == propertyPath && sel.second == keyframeIndex) {
            isSelected = true;
            break;
        }
    }
    
    if (!isSelected) return;
    
    // Convert time/value to screen coordinates
    auto TimeValueToScreen = [&](float time, float value) -> ImVec2 {
        float normalizedTime = (time - timeOffset_) / timeRange_;
        float normalizedValue = (value - valueOffset_) / valueRange_;
        float x = canvasPos.x + normalizedTime * canvasSize.x;
        float y = canvasPos.y + (1.0f - normalizedValue) * canvasSize.y;
        return ImVec2(x, y);
    };
    
    ImVec2 keyPos = TimeValueToScreen(keyframe.time, keyframe.value);
    ImVec2 mousePos = io.MousePos;
    
    float valueScale = valueRange_ / canvasSize.y;
    float tangentLen = 30.0f;
    
    // Check out tangent handle
    if (keyframeIndex < curve.keys.size() - 1) {
        ImVec2 tangentEnd(keyPos.x + tangentLen, keyPos.y - keyframe.outTangent * tangentLen * valueScale);
        float dist = std::sqrt((mousePos.x - tangentEnd.x) * (mousePos.x - tangentEnd.x) + 
                              (mousePos.y - tangentEnd.y) * (mousePos.y - tangentEnd.y));
        
        if (dist < 8.0f && io.MouseDown[0]) {
            // Drag out tangent
            float dx = mousePos.x - keyPos.x;
            float dy = keyPos.y - mousePos.y; // Flip Y
            if (std::abs(dx) > 0.1f) {
                float newTangent = (dy / dx) / valueScale;
                keyframe.outTangent = newTangent;
                keyframe.tangentMode = static_cast<int>(TangentMode::Free);
            }
        }
    }
    
    // Check in tangent handle
    if (keyframeIndex > 0) {
        ImVec2 tangentEnd(keyPos.x - tangentLen, keyPos.y + keyframe.inTangent * tangentLen * valueScale);
        float dist = std::sqrt((mousePos.x - tangentEnd.x) * (mousePos.x - tangentEnd.x) + 
                              (mousePos.y - tangentEnd.y) * (mousePos.y - tangentEnd.y));
        
        if (dist < 8.0f && io.MouseDown[0]) {
            // Drag in tangent
            float dx = keyPos.x - mousePos.x;
            float dy = mousePos.y - keyPos.y; // Flip Y
            if (std::abs(dx) > 0.1f) {
                float newTangent = (dy / dx) / valueScale;
                keyframe.inTangent = newTangent;
                keyframe.tangentMode = static_cast<int>(TangentMode::Free);
            }
        }
    }
}

} // namespace UI
} // namespace Engine
