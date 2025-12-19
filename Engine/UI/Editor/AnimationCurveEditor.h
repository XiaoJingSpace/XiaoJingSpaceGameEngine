#pragma once

#include "../../Asset/AnimationClip.h"
#include <string>
#include <vector>
#include <memory>

namespace Engine {
namespace UI {

/**
 * @brief Animation Curve Editor Component
 * 
 * Reusable component for editing animation curves
 * Used by AnimationWindow and other editors
 */
class AnimationCurveEditor {
public:
    AnimationCurveEditor();
    ~AnimationCurveEditor() = default;
    
    /**
     * @brief Render curve editor
     * @param curve Animation curve to edit
     * @param propertyPath Property path for the curve
     * @param size Editor size
     * @return True if curve was modified
     */
    bool Render(Asset::AnimationCurve<float>& curve, const std::string& propertyPath, const ImVec2& size);
    
    /**
     * @brief Set time range
     */
    void SetTimeRange(float minTime, float maxTime) {
        minTime_ = minTime;
        maxTime_ = maxTime;
    }
    
    /**
     * @brief Set value range
     */
    void SetValueRange(float minValue, float maxValue) {
        minValue_ = minValue;
        maxValue_ = maxValue;
    }
    
    /**
     * @brief Get selected keyframes
     */
    const std::vector<size_t>& GetSelectedKeyframes() const { return selectedKeyframes_; }
    
    /**
     * @brief Clear selection
     */
    void ClearSelection() { selectedKeyframes_.clear(); }

private:
    // View settings
    float minTime_ = 0.0f;
    float maxTime_ = 10.0f;
    float minValue_ = -10.0f;
    float maxValue_ = 10.0f;
    float zoomLevel_ = 1.0f;
    float panX_ = 0.0f;
    float panY_ = 0.0f;
    
    // Selection
    std::vector<size_t> selectedKeyframes_;
    
    // Interaction state
    bool isDragging_ = false;
    size_t draggedKeyframe_ = SIZE_MAX;
    
    // Helper methods
    ImVec2 TimeValueToScreen(float time, float value, const ImVec2& canvasPos, const ImVec2& canvasSize);
    void ScreenToTimeValue(const ImVec2& screenPos, const ImVec2& canvasPos, const ImVec2& canvasSize, 
                          float& time, float& value);
    void DrawCurve(const Asset::AnimationCurve<float>& curve, const ImVec2& canvasPos, const ImVec2& canvasSize, 
                   const ImVec4& color);
    void DrawKeyframes(Asset::AnimationCurve<float>& curve, const ImVec2& canvasPos, const ImVec2& canvasSize);
    bool HandleKeyframeInteraction(Asset::AnimationCurve<float>& curve, const ImVec2& canvasPos, const ImVec2& canvasSize);
};

} // namespace UI
} // namespace Engine
