#pragma once

#include "../../Systems/Animation/Animator.h"
#include <string>
#include <vector>
#include <map>

namespace Engine {
namespace UI {

/**
 * @brief State Machine Editor Component
 * 
 * Reusable component for editing animator state machines
 * Used by AnimatorWindow
 */
class StateMachineEditor {
public:
    StateMachineEditor();
    ~StateMachineEditor() = default;
    
    /**
     * @brief Render state machine editor
     * @param animator Animator to edit
     * @param size Editor size
     * @return True if state machine was modified
     */
    bool Render(Systems::Animation::Animator* animator, const ImVec2& size);
    
    /**
     * @brief Set pan offset
     */
    void SetPan(float x, float y) {
        panX_ = x;
        panY_ = y;
    }
    
    /**
     * @brief Set zoom level
     */
    void SetZoom(float zoom) {
        zoomLevel_ = zoom;
    }
    
    /**
     * @brief Get selected state
     */
    const std::string& GetSelectedState() const { return selectedStateName_; }

private:
    // View settings
    float panX_ = 0.0f;
    float panY_ = 0.0f;
    float zoomLevel_ = 1.0f;
    
    // Selection
    std::string selectedStateName_;
    
    // State positions
    std::map<std::string, ImVec2> statePositions_;
    
    // Interaction state
    bool isDragging_ = false;
    std::string draggedState_;
    ImVec2 dragStartPos_;
    
    // Helper methods
    void DrawStateNode(const std::string& stateName, const Systems::Animation::AnimationState& state,
                      const ImVec2& position, const ImVec2& canvasPos);
    void DrawTransition(const Systems::Animation::StateTransition& transition,
                       const ImVec2& fromPos, const ImVec2& toPos, const ImVec2& canvasPos);
    bool HandleStateInteraction(const ImVec2& canvasPos, const ImVec2& canvasSize);
    ImVec2 GetStatePosition(const std::string& stateName);
    void SetStatePosition(const std::string& stateName, const ImVec2& position);
};

} // namespace UI
} // namespace Engine
