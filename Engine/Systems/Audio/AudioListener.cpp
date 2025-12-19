#include "AudioListener.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "AudioManager.h"
#include <cmath>

namespace Engine {
namespace Systems {
namespace Audio {

AudioListener::AudioListener() {
}

AudioListener::~AudioListener() {
    if (m_initialized) {
        // Cleanup listener (AudioManager handles OpenAL cleanup)
        m_initialized = false;
    }
}

void AudioListener::Initialize() {
    if (m_initialized) {
        return;
    }
    
    // Initialize OpenAL listener (AudioManager handles initialization)
    // Ensure AudioManager is initialized
    if (!AudioManager::GetInstance().IsInitialized()) {
        if (!AudioManager::GetInstance().Initialize()) {
            return;  // Failed to initialize AudioManager
        }
    }
    
    m_initialized = true;
}

void AudioListener::Update() {
    if (!m_initialized) {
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
    
    // Update listener position and orientation
    // Note: Requires OpenAL library to be linked
    AudioManager::GetInstance().SetListenerTransform(
        transform->position,
        transform->rotation
    );
}

} // namespace Audio
} // namespace Systems
} // namespace Engine
