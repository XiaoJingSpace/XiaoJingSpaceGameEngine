#pragma once

#include "../EditorWindow.h"
#include "../../../Systems/Animation/Animator.h"
#include <memory>
#include <string>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Animator Window
 * 
 * Unity-style animator window for editing animation controllers
 * Supports state machine visualization, state editing, and transition management
 */
class AnimatorWindow : public EditorWindow {
public:
    AnimatorWindow();
    ~AnimatorWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Current animator being edited
    Systems::Animation::Animator* currentAnimator_ = nullptr;
    
    // State machine editor state
    float panX_ = 0.0f;
    float panY_ = 0.0f;
    float zoomLevel_ = 1.0f;
    
    // Selected state
    std::string selectedStateName_;
    
    // UI rendering
    void RenderToolbar();
    void RenderStateMachine();
    void RenderParametersPanel();
    void RenderLayersPanel();
    void RenderStateProperties();
    
    // State machine interaction
    void DrawStateNode(const std::string& stateName, const Systems::Animation::AnimationState& state, 
                      const ImVec2& position);
    void DrawTransition(const Systems::Animation::StateTransition& transition,
                       const ImVec2& fromPos, const ImVec2& toPos);
    void HandleStateInteraction();
    void HandleTransitionCreation();
    
    // Helper methods
    ImVec2 GetStatePosition(const std::string& stateName);
    void SetStatePosition(const std::string& stateName, const ImVec2& position);
    
    // State positions (for layout)
    std::map<std::string, ImVec2> statePositions_;
};

} // namespace UI
} // namespace Engine
