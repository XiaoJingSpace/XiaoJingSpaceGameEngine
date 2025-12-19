#pragma once

#include "../EditorWindow.h"
#include "../../../Asset/AnimationClip.h"
#include <memory>
#include <string>

namespace Engine {
namespace UI {

/**
 * @brief Animation Window
 * 
 * Unity-style animation window for editing animation clips
 * Supports curve editing, keyframe manipulation, and animation preview
 */
class AnimationWindow : public EditorWindow {
public:
    AnimationWindow();
    ~AnimationWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Current animation clip being edited
    std::shared_ptr<Asset::AnimationClip> currentClip_;
    
    // Animation preview state
    bool isPlaying_ = false;
    bool isPaused_ = false;
    float previewTime_ = 0.0f;
    float previewSpeed_ = 1.0f;
    
    // Curve editor state
    float timeRange_ = 10.0f; // Time range visible in editor
    float valueRange_ = 10.0f; // Value range visible in editor
    float timeOffset_ = 0.0f; // Time offset for panning
    float valueOffset_ = 0.0f; // Value offset for panning
    float zoomLevel_ = 1.0f; // Zoom level
    
    // Selected keyframes
    std::vector<std::pair<std::string, size_t>> selectedKeyframes_; // (propertyPath, keyframeIndex)
    
    // Selected property for editing
    std::string selectedPropertyPath_;
    std::string selectedPropertyName_;
    
    // Tangent editing state
    enum class TangentMode {
        Auto,
        Linear,
        Constant,
        Free,
        ClampedAuto
    };
    TangentMode tangentMode_ = TangentMode::Auto;
    bool showTangents_ = true;
    
    // UI rendering
    void RenderToolbar();
    void RenderCurveEditor();
    void RenderDopeSheet();
    void RenderAnimationPreview();
    void RenderPropertyList();
    void RenderKeyframeProperties();
    
    // Curve editing helpers
    void DrawCurve(const std::string& propertyPath, const Asset::AnimationCurve<float>& curve, const ImVec4& color);
    void HandleKeyframeInteraction(const std::string& propertyPath, size_t keyframeIndex);
    void HandleTangentInteraction(const std::string& propertyPath, size_t keyframeIndex);
    void AddKeyframe(const std::string& propertyPath, float time, float value);
    void DeleteKeyframe(const std::string& propertyPath, size_t keyframeIndex);
    void MoveKeyframe(const std::string& propertyPath, size_t keyframeIndex, float newTime, float newValue);
    void SetTangentMode(const std::string& propertyPath, size_t keyframeIndex, TangentMode mode);
    void UpdateTangents(const std::string& propertyPath, size_t keyframeIndex);
};

} // namespace UI
} // namespace Engine
