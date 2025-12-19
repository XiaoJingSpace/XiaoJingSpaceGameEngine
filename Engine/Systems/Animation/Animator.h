#pragma once

#include "../../Asset/AnimationClip.h"
#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include <string>
#include <vector>
#include <map>

namespace Engine {
namespace Systems {
namespace Animation {

// Forward declaration
class GameObject;

/**
 * @brief Animation state transition condition
 */
struct TransitionCondition {
    enum class ConditionType {
        Float,
        Bool,
        Trigger
    };
    
    ConditionType type;
    std::string parameterName;
    float floatValue = 0.0f;
    bool boolValue = false;
    enum class CompareMode {
        Greater,
        Less,
        Equals,
        NotEquals
    } compareMode = CompareMode::Equals;
};

/**
 * @brief Animation state transition
 */
struct StateTransition {
    std::string fromState;
    std::string toState;
    float duration = 0.25f;  // Transition duration in seconds
    bool hasExitTime = false;
    float exitTime = 0.0f;  // Normalized time to exit
    std::vector<TransitionCondition> conditions;
};

/**
 * @brief Animation state
 */
struct AnimationState {
    std::string name;
    std::shared_ptr<Asset::AnimationClip> clip;
    float normalizedTime = 0.0f;
    float speed = 1.0f;
    bool isPlaying = false;
    bool isDefaultState = false;
    std::vector<StateTransition> transitions;
};

/**
 * @brief Unity-style Animator component
 * 
 * Plays animation clips and manages animation states
 */
class Animator : public Component {
public:
    Animator();
    ~Animator() override;

    // Animation control
    void Play(const std::string& stateName);
    void Play(const std::string& stateName, int layer);
    void CrossFade(const std::string& stateName, float transitionDuration);
    void Stop();
    void Stop(const std::string& stateName);

    // State management
    bool HasState(const std::string& stateName) const;
    AnimationState* GetState(const std::string& stateName);
    void AddState(const std::string& name, std::shared_ptr<Asset::AnimationClip> clip);
    void SetDefaultState(const std::string& stateName);
    
    // Transitions
    void AddTransition(const std::string& fromState, const std::string& toState, 
                      float duration = 0.25f);
    void AddTransition(const StateTransition& transition);
    bool CheckTransitions();

    // Parameters
    void SetFloat(const std::string& name, float value);
    void SetBool(const std::string& name, bool value);
    void SetTrigger(const std::string& name);
    float GetFloat(const std::string& name) const;
    bool GetBool(const std::string& name) const;

    // Update
    void Update(double deltaTime) override;

    // Properties
    bool IsPlaying() const { return m_isPlaying; }
    float GetCurrentTime() const { return m_currentTime; }
    
    // Accessors for editor
    // Get all states
    const std::map<std::string, AnimationState>& GetAllStates() const { return m_states; }
    std::vector<std::string> GetAllStateNames() const;
    
    // Get all parameters
    const std::map<std::string, float>& GetAllFloatParameters() const { return m_floatParameters; }
    const std::map<std::string, bool>& GetAllBoolParameters() const { return m_boolParameters; }
    const std::map<std::string, bool>& GetAllTriggers() const { return m_triggers; }
    
    // Get current state name
    const std::string& GetCurrentStateName() const { return m_currentStateName; }

private:
    std::map<std::string, AnimationState> m_states;
    std::string m_currentStateName;
    AnimationState* m_currentState = nullptr;
    bool m_isPlaying = false;
    float m_currentTime = 0.0f;
    
    // Blending state
    AnimationState* m_blendingState = nullptr;
    float m_blendTime = 0.0f;
    float m_blendDuration = 0.0f;
    bool m_isBlending = false;

    std::map<std::string, float> m_floatParameters;
    std::map<std::string, bool> m_boolParameters;
    std::map<std::string, bool> m_triggers;

    void UpdateAnimation(double deltaTime);
    void ApplyAnimationToGameObject();
    void UpdateBlending(double deltaTime);
    void BlendAnimations(Math::Vector3d& position, Math::Quaterniond& rotation, Math::Vector3d& scale);
    bool EvaluateTransitionCondition(const TransitionCondition& condition) const;
};

} // namespace Animation
} // namespace Systems
} // namespace Engine
