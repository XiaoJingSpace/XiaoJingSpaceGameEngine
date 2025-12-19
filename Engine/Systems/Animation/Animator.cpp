#include "Animator.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace Animation {

Animator::Animator() {
}

Animator::~Animator() {
}

void Animator::Play(const std::string& stateName) {
    Play(stateName, 0);
}

void Animator::Play(const std::string& stateName, int layer) {
    auto it = m_states.find(stateName);
    if (it != m_states.end()) {
        m_currentStateName = stateName;
        m_currentState = &it->second;
        m_currentState->isPlaying = true;
        m_currentState->normalizedTime = 0.0f;
        m_isPlaying = true;
        m_currentTime = 0.0f;
    }
}

void Animator::CrossFade(const std::string& stateName, float transitionDuration) {
    auto it = m_states.find(stateName);
    if (it != m_states.end()) {
        if (m_currentState) {
            // Start blending
            m_blendingState = &it->second;
            m_blendTime = 0.0f;
            m_blendDuration = transitionDuration;
            m_isBlending = true;
            m_blendingState->isPlaying = true;
            m_blendingState->normalizedTime = 0.0f;
        } else {
            Play(stateName);
        }
    }
}

void Animator::Stop() {
    m_isPlaying = false;
    if (m_currentState) {
        m_currentState->isPlaying = false;
    }
}

void Animator::Stop(const std::string& stateName) {
    auto it = m_states.find(stateName);
    if (it != m_states.end()) {
        it->second.isPlaying = false;
        if (m_currentState == &it->second) {
            m_isPlaying = false;
        }
    }
}

bool Animator::HasState(const std::string& stateName) const {
    return m_states.find(stateName) != m_states.end();
}

AnimationState* Animator::GetState(const std::string& stateName) {
    auto it = m_states.find(stateName);
    if (it != m_states.end()) {
        return &it->second;
    }
    return nullptr;
}

void Animator::AddState(const std::string& name, std::shared_ptr<Asset::AnimationClip> clip) {
    AnimationState state;
    state.name = name;
    state.clip = clip;
    m_states[name] = state;
}

void Animator::SetFloat(const std::string& name, float value) {
    m_floatParameters[name] = value;
}

void Animator::SetBool(const std::string& name, bool value) {
    m_boolParameters[name] = value;
}

void Animator::SetTrigger(const std::string& name) {
    m_triggers[name] = true;
}

float Animator::GetFloat(const std::string& name) const {
    auto it = m_floatParameters.find(name);
    if (it != m_floatParameters.end()) {
        return it->second;
    }
    return 0.0f;
}

bool Animator::GetBool(const std::string& name) const {
    auto it = m_boolParameters.find(name);
    if (it != m_boolParameters.end()) {
        return it->second;
    }
    return false;
}

void Animator::Update(double deltaTime) {
    // Check for state transitions
    if (m_currentState) {
        CheckTransitions();
    }
    
    // Update blending
    if (m_isBlending) {
        UpdateBlending(deltaTime);
    }
    
    if (!m_isPlaying || !m_currentState || !m_currentState->clip) {
        return;
    }

    UpdateAnimation(deltaTime);
    ApplyAnimationToGameObject();
}

void Animator::UpdateAnimation(double deltaTime) {
    if (!m_currentState || !m_currentState->clip) {
        return;
    }

    m_currentTime += deltaTime * m_currentState->speed;
    
    float clipLength = m_currentState->clip->GetLength();
    if (clipLength > 0.0f) {
        m_currentState->normalizedTime = m_currentTime / clipLength;
        
        if (m_currentState->clip->IsLooping()) {
            m_currentState->normalizedTime = std::fmod(m_currentState->normalizedTime, 1.0f);
        } else {
            m_currentState->normalizedTime = std::clamp(m_currentState->normalizedTime, 0.0f, 1.0f);
            if (m_currentState->normalizedTime >= 1.0f) {
                m_isPlaying = false;
            }
        }
    }
}

void Animator::UpdateBlending(double deltaTime) {
    if (!m_blendingState || !m_blendingState->clip) {
        m_isBlending = false;
        return;
    }
    
    m_blendTime += deltaTime;
    
    if (m_blendTime >= m_blendDuration) {
        // Blending complete
        m_currentState = m_blendingState;
        m_currentStateName = m_blendingState->name;
        m_currentTime = m_blendingState->normalizedTime * m_blendingState->clip->GetLength();
        m_isBlending = false;
        m_blendingState = nullptr;
    } else {
        // Update blending state animation
        float blendSpeed = m_blendingState->speed;
        float blendTime = m_blendTime * blendSpeed;
        float clipLength = m_blendingState->clip->GetLength();
        if (clipLength > 0.0f) {
            m_blendingState->normalizedTime = blendTime / clipLength;
            if (m_blendingState->clip->IsLooping()) {
                m_blendingState->normalizedTime = std::fmod(m_blendingState->normalizedTime, 1.0f);
            } else {
                m_blendingState->normalizedTime = std::clamp(m_blendingState->normalizedTime, 0.0f, 1.0f);
            }
        }
    }
}

void Animator::BlendAnimations(Math::Vector3d& position, Math::Quaterniond& rotation, Math::Vector3d& scale) {
    if (!m_isBlending || !m_currentState || !m_currentState->clip || 
        !m_blendingState || !m_blendingState->clip) {
        return;
    }
    
    // Evaluate both animations
    Math::Vector3d pos1, pos2;
    Math::Quaterniond rot1, rot2;
    Math::Vector3d scale1, scale2;
    
    std::string path = "";
    float time1 = static_cast<float>(m_currentTime);
    float time2 = m_blendingState->normalizedTime * m_blendingState->clip->GetLength();
    
    m_currentState->clip->Evaluate(time1, path, pos1, rot1, scale1);
    m_blendingState->clip->Evaluate(time2, path, pos2, rot2, scale2);
    
    // Calculate blend factor
    float blendFactor = m_blendTime / m_blendDuration;
    blendFactor = std::clamp(blendFactor, 0.0f, 1.0f);
    
    // Blend position and scale (linear interpolation)
    position = pos1 * (1.0f - blendFactor) + pos2 * blendFactor;
    scale = scale1 * (1.0f - blendFactor) + scale2 * blendFactor;
    
    // Blend rotation (spherical linear interpolation)
    // Calculate dot product manually
    double dot = rot1.w * rot2.w + rot1.x * rot2.x + rot1.y * rot2.y + rot1.z * rot2.z;
    if (dot < 0.0) {
        rot2.w = -rot2.w;
        rot2.x = -rot2.x;
        rot2.y = -rot2.y;
        rot2.z = -rot2.z;
        dot = -dot;
    }
    
    if (dot > 0.9995) {
        // Very close, use linear interpolation
        rotation.w = rot1.w * (1.0 - blendFactor) + rot2.w * blendFactor;
        rotation.x = rot1.x * (1.0 - blendFactor) + rot2.x * blendFactor;
        rotation.y = rot1.y * (1.0 - blendFactor) + rot2.y * blendFactor;
        rotation.z = rot1.z * (1.0 - blendFactor) + rot2.z * blendFactor;
    } else {
        // Spherical interpolation
        double theta = std::acos(std::clamp(dot, -1.0, 1.0));
        double sinTheta = std::sin(theta);
        double w1 = std::sin((1.0 - blendFactor) * theta) / sinTheta;
        double w2 = std::sin(blendFactor * theta) / sinTheta;
        rotation.w = rot1.w * w1 + rot2.w * w2;
        rotation.x = rot1.x * w1 + rot2.x * w2;
        rotation.y = rot1.y * w1 + rot2.y * w2;
        rotation.z = rot1.z * w1 + rot2.z * w2;
    }
    
    // Normalize
    double mag = std::sqrt(rotation.w * rotation.w + rotation.x * rotation.x + 
                          rotation.y * rotation.y + rotation.z * rotation.z);
    if (mag > 1e-9) {
        rotation.w /= mag;
        rotation.x /= mag;
        rotation.y /= mag;
        rotation.z /= mag;
    }
}

void Animator::ApplyAnimationToGameObject() {
    if (!m_currentState || !m_currentState->clip || !GetGameObject()) {
        return;
    }

    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return;
    }

    auto* transform = gameObject->GetTransform();
    if (!transform) {
        return;
    }

    // Evaluate animation at current time
    Math::Vector3d position;
    Math::Quaterniond rotation;
    Math::Vector3d scale;

    std::string path = "";  // Root path
    float time = static_cast<float>(m_currentTime);
    m_currentState->clip->Evaluate(time, path, position, rotation, scale);
    
    // Blend if blending
    if (m_isBlending) {
        BlendAnimations(position, rotation, scale);
    }

    // Apply to transform
    transform->localPosition = position;
    transform->localRotation = rotation;
    transform->localScale = scale;
    transform->UpdateWorldTransform();
}

std::vector<std::string> Animator::GetAllStateNames() const {
    std::vector<std::string> names;
    names.reserve(m_states.size());
    for (const auto& [name, state] : m_states) {
        names.push_back(name);
    }
    return names;
}

} // namespace Animation
} // namespace Systems
} // namespace Engine
