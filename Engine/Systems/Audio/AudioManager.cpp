#include "AudioManager.h"
#include "../../Core/Log.h"
#include <algorithm>

// OpenAL includes
#ifdef _WIN32
#include <al.h>
#include <alc.h>
#else
#include <AL/al.h>
#include <AL/alc.h>
#endif

namespace Engine {
namespace Systems {
namespace Audio {

AudioManager& AudioManager::GetInstance() {
    static AudioManager instance;
    return instance;
}

bool AudioManager::Initialize() {
    if (m_initialized) {
        return true;
    }
    
    // Initialize OpenAL
    // Note: Requires OpenAL library to be linked
    m_alDevice = alcOpenDevice(nullptr);
    if (!m_alDevice) {
        Core::Log::Error("AudioManager::Initialize: Failed to open OpenAL device");
        return false;
    }
    
    m_alContext = alcCreateContext(static_cast<ALCdevice*>(m_alDevice), nullptr);
    if (!m_alContext) {
        Core::Log::Error("AudioManager::Initialize: Failed to create OpenAL context");
        alcCloseDevice(static_cast<ALCdevice*>(m_alDevice));
        m_alDevice = nullptr;
        return false;
    }
    
    if (!alcMakeContextCurrent(static_cast<ALCcontext*>(m_alContext))) {
        Core::Log::Error("AudioManager::Initialize: Failed to make OpenAL context current");
        alcDestroyContext(static_cast<ALCcontext*>(m_alContext));
        m_alContext = nullptr;
        alcCloseDevice(static_cast<ALCdevice*>(m_alDevice));
        m_alDevice = nullptr;
        return false;
    }
    
    // Pre-allocate audio sources
    m_availableSources.reserve(MAX_SOURCES);
    m_availableSources.resize(MAX_SOURCES);
    
    // Generate OpenAL sources
    // Note: Requires OpenAL library to be linked
    alGenSources(MAX_SOURCES, m_availableSources.data());
    
    // Check for errors
    ALenum error = alGetError();
    if (error != AL_NO_ERROR) {
        Core::Log::WarningFmt("AudioManager::Initialize: OpenAL error during source generation: %d", error);
        // Continue anyway - some sources may have been created
    }
    
    m_initialized = true;
    Core::Log::Info("AudioManager::Initialize: OpenAL initialized successfully");
    return true;
}

void AudioManager::Shutdown() {
    if (!m_initialized) {
        return;
    }
    
    // Release all sources
    for (uint32_t sourceId : m_usedSources) {
        ReleaseSource(sourceId);
    }
    m_usedSources.clear();
    
    // Delete OpenAL sources
    // Note: Requires OpenAL library to be linked
    if (!m_availableSources.empty()) {
        alDeleteSources(static_cast<ALsizei>(m_availableSources.size()), m_availableSources.data());
        m_availableSources.clear();
    }
    
    // Cleanup OpenAL
    // Note: Requires OpenAL library to be linked
    if (m_alContext) {
        alcMakeContextCurrent(nullptr);
        alcDestroyContext(static_cast<ALCcontext*>(m_alContext));
        m_alContext = nullptr;
    }
    
    if (m_alDevice) {
        alcCloseDevice(static_cast<ALCdevice*>(m_alDevice));
        m_alDevice = nullptr;
    }
    
    m_initialized = false;
    Core::Log::Info("AudioManager::Shutdown: OpenAL shutdown complete");
}

void AudioManager::Update() {
    if (!m_initialized) {
        return;
    }
    
    // Update audio sources, cleanup finished sources
    // Note: Requires OpenAL library to be linked
    // Check all used sources and release those that have finished playing
    auto it = m_usedSources.begin();
    while (it != m_usedSources.end()) {
        uint32_t sourceId = *it;
        ALint state;
        alGetSourcei(sourceId, AL_SOURCE_STATE, &state);
        
        if (state == AL_STOPPED) {
            // Source has finished playing, release it
            it = m_usedSources.erase(it);
            m_availableSources.push_back(sourceId);
            
            // Clean up the source
            alSourcei(sourceId, AL_BUFFER, 0);
        } else {
            ++it;
        }
    }
}

uint32_t AudioManager::AcquireSource() {
    if (!m_initialized) {
        return 0;
    }
    
    if (!m_availableSources.empty()) {
        uint32_t sourceId = m_availableSources.back();
        m_availableSources.pop_back();
        m_usedSources.push_back(sourceId);
        return sourceId;
    }
    
    return 0;  // No available sources
}

void AudioManager::ReleaseSource(uint32_t sourceId) {
    if (sourceId == 0) {
        return;
    }
    
    auto it = std::find(m_usedSources.begin(), m_usedSources.end(), sourceId);
    if (it != m_usedSources.end()) {
        m_usedSources.erase(it);
        m_availableSources.push_back(sourceId);
        
        // Stop and cleanup OpenAL source
        // Note: Requires OpenAL library to be linked
        alSourceStop(sourceId);
        alSourcei(sourceId, AL_BUFFER, 0);
    }
}

void AudioManager::SetListenerTransform(const Math::Vector3d& position, const Math::Quaterniond& rotation) {
    if (!m_initialized) {
        return;
    }
    
    // Update OpenAL listener position and orientation
    // Note: Requires OpenAL library to be linked
    ALfloat pos[3] = { static_cast<ALfloat>(position.x), 
                       static_cast<ALfloat>(position.y), 
                       static_cast<ALfloat>(position.z) };
    alListener3f(AL_POSITION, pos[0], pos[1], pos[2]);
    
    // Calculate forward and up vectors from rotation
    Math::Vector3d forward = rotation * Math::Vector3d::forward;
    Math::Vector3d up = rotation * Math::Vector3d::up;
    ALfloat orientation[6] = {
        static_cast<ALfloat>(forward.x), static_cast<ALfloat>(forward.y), static_cast<ALfloat>(forward.z),
        static_cast<ALfloat>(up.x), static_cast<ALfloat>(up.y), static_cast<ALfloat>(up.z)
    };
    alListenerfv(AL_ORIENTATION, orientation);
}

void AudioManager::SetMasterVolume(float volume) {
    m_masterVolume = std::max(0.0f, std::min(1.0f, volume));
    // Update OpenAL listener gain
    // Note: Requires OpenAL library to be linked
    alListenerf(AL_GAIN, m_masterVolume);
}

} // namespace Audio
} // namespace Systems
} // namespace Engine
