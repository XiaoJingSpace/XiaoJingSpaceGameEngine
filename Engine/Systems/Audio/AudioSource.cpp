#include "AudioSource.h"
#include "AudioManager.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "../../Core/Log.h"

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

AudioSource::AudioSource()
    : m_playing(false)
    , m_paused(false)
    , m_loop(false)
    , m_volume(1.0f)
    , m_pitch(1.0f)
    , m_spatialBlend(0.0f)
    , m_minDistance(1.0f)
    , m_maxDistance(500.0f)
    , m_dopplerLevel(1.0f)
    , m_rolloffMode(RolloffMode::Logarithmic)
    , m_sourceId(0)
{
}

AudioSource::~AudioSource() {
    ReleaseSource();
}

void AudioSource::SetClip(Asset::AudioClip* clip) {
    if (m_clip == clip) {
        return;
    }
    
    // Stop current playback if any
    if (m_playing) {
        Stop();
    }
    
    m_clip = clip;
    
    // If enabled and clip is set, prepare for playback
    if (IsEnabled() && m_clip && m_clip->IsLoaded()) {
        // Upload audio data to OpenAL buffer
        // Note: Requires OpenAL library to be linked
        if (m_sourceId == 0) {
            AcquireSource();
        }
        if (m_sourceId != 0 && !m_clip->GetData().empty()) {
            ALuint bufferId = m_clip->GetOpenALBuffer();
            if (bufferId == 0) {
                // Create buffer from audio data
                ALenum format = GetOpenALFormat(m_clip);
                if (format != AL_NONE) {
                    alGenBuffers(1, &bufferId);
                    if (bufferId != 0) {
                        const auto& data = m_clip->GetData();
                        // Skip WAV header (44 bytes for standard WAV)
                        size_t dataOffset = 0;
                        if (m_clip->GetAudioType() == Asset::AudioClip::AudioType::WAV && data.size() > 44) {
                            dataOffset = 44;  // Skip WAV header
                        }
                        size_t audioDataSize = data.size() - dataOffset;
                        alBufferData(bufferId, format, 
                                    data.data() + dataOffset, 
                                    static_cast<ALsizei>(audioDataSize),
                                    m_clip->GetSampleRate());
                        m_clip->SetOpenALBuffer(bufferId);
                    }
                }
            }
            if (bufferId != 0) {
                alSourcei(m_sourceId, AL_BUFFER, static_cast<ALint>(bufferId));
            }
        }
    }
}

void AudioSource::Play() {
    if (!m_clip || !m_clip->IsLoaded()) {
        Core::Log::Warning("AudioSource::Play: No clip set or clip not loaded");
        return;
    }
    
    if (!IsEnabled()) {
        return;
    }
    
    // Acquire source if needed
    if (m_sourceId == 0) {
        AcquireSource();
        if (m_sourceId == 0) {
            Core::Log::Warning("AudioSource::Play: Failed to acquire audio source");
            return;
        }
    }
    
    // Start playback using OpenAL
    // Note: Requires OpenAL library to be linked
    alSourcePlay(m_sourceId);
    
    m_playing = true;
    m_paused = false;
}

void AudioSource::Stop() {
    if (m_sourceId == 0) {
        return;
    }
    
    // Stop playback using OpenAL
    // Note: Requires OpenAL library to be linked
    alSourceStop(m_sourceId);
    
    m_playing = false;
    m_paused = false;
}

void AudioSource::Pause() {
    if (!m_playing || m_sourceId == 0) {
        return;
    }
    
    // Pause playback using OpenAL
    // Note: Requires OpenAL library to be linked
    alSourcePause(m_sourceId);
    
    m_paused = true;
}

void AudioSource::UnPause() {
    if (!m_paused || m_sourceId == 0) {
        return;
    }
    
    // Resume playback using OpenAL
    // Note: Requires OpenAL library to be linked
    alSourcePlay(m_sourceId);
    
    m_paused = false;
}

void AudioSource::SetVolume(float volume) {
    m_volume = std::max(0.0f, std::min(1.0f, volume));
    
    if (m_sourceId != 0) {
        // Set OpenAL source volume
        // Note: Requires OpenAL library to be linked
        alSourcef(m_sourceId, AL_GAIN, m_volume);
    }
}

void AudioSource::SetPitch(float pitch) {
    m_pitch = std::max(0.1f, std::min(3.0f, pitch));
    
    if (m_sourceId != 0) {
        // Set OpenAL source pitch
        // Note: Requires OpenAL library to be linked
        alSourcef(m_sourceId, AL_PITCH, m_pitch);
    }
}

void AudioSource::SetLoop(bool loop) {
    m_loop = loop;
    
    if (m_sourceId != 0) {
        // Set OpenAL source loop
        // Note: Requires OpenAL library to be linked
        alSourcei(m_sourceId, AL_LOOPING, loop ? AL_TRUE : AL_FALSE);
    }
}

void AudioSource::SetSpatialBlend(float blend) {
    m_spatialBlend = std::max(0.0f, std::min(1.0f, blend));
    Update3DAudio();
}

void AudioSource::SetMinDistance(float distance) {
    m_minDistance = std::max(0.0f, distance);
    Update3DAudio();
}

void AudioSource::SetMaxDistance(float distance) {
    m_maxDistance = std::max(m_minDistance, distance);
    Update3DAudio();
}

void AudioSource::SetDopplerLevel(float level) {
    m_dopplerLevel = std::max(0.0f, level);
    
    if (m_sourceId != 0) {
        // Set OpenAL doppler factor
        // Note: Requires OpenAL library to be linked
        alSourcef(m_sourceId, AL_DOPPLER_FACTOR, m_dopplerLevel);
    }
}

void AudioSource::SetRolloffMode(RolloffMode mode) {
    m_rolloffMode = mode;
    Update3DAudio();
}

void AudioSource::Update(double deltaTime) {
    if (!m_playing || m_sourceId == 0) {
        return;
    }
    
    // Update 3D audio position
    if (m_spatialBlend > 0.0f) {
        Update3DAudio();
    }
    
    // Check if playback finished
    // Note: Requires OpenAL library to be linked
    ALint state;
    alGetSourcei(m_sourceId, AL_SOURCE_STATE, &state);
    if (state == AL_STOPPED && !m_loop) {
        m_playing = false;
    }
}

void AudioSource::OnEnable() {
    Component::OnEnable();
    
    // Resume playback if was paused
    if (m_paused) {
        UnPause();
    }
}

void AudioSource::OnDisable() {
    Component::OnDisable();
    
    // Pause playback
    if (m_playing) {
        Pause();
    }
}

void AudioSource::OnDestroy() {
    ReleaseSource();
    Component::OnDestroy();
}

void AudioSource::Update3DAudio() {
    if (m_sourceId == 0 || m_spatialBlend <= 0.0f) {
        return;
    }
    
    GameObject* gameObject = GetGameObject();
    if (!gameObject) {
        return;
    }
    
    Transform* transform = gameObject->GetTransform();
    if (!transform) {
        return;
    }
    
    // Update source position
    Math::Vector3d position = transform->position;
    
    // Set OpenAL source position
    // Note: Requires OpenAL library to be linked
    ALfloat pos[3] = { static_cast<ALfloat>(position.x), 
                       static_cast<ALfloat>(position.y), 
                       static_cast<ALfloat>(position.z) };
    alSource3f(m_sourceId, AL_POSITION, pos[0], pos[1], pos[2]);
    
    // Update source velocity (simplified - would track previous position for accurate velocity)
    // For now, use zero velocity (can be enhanced later to track previous position)
    ALfloat vel[3] = { 0.0f, 0.0f, 0.0f };
    alSource3f(m_sourceId, AL_VELOCITY, vel[0], vel[1], vel[2]);
    
    // Update distance model
    // Set OpenAL distance model based on rolloff mode
    // Note: Requires OpenAL library to be linked
    alSourcef(m_sourceId, AL_REFERENCE_DISTANCE, m_minDistance);
    alSourcef(m_sourceId, AL_MAX_DISTANCE, m_maxDistance);
    
    ALenum distanceModel = AL_INVERSE_DISTANCE_CLAMPED;
    switch (m_rolloffMode) {
        case RolloffMode::Logarithmic:
            distanceModel = AL_INVERSE_DISTANCE_CLAMPED;
            break;
        case RolloffMode::Linear:
            distanceModel = AL_LINEAR_DISTANCE_CLAMPED;
            break;
        case RolloffMode::Custom:
            // Custom rolloff would require custom distance model
            distanceModel = AL_INVERSE_DISTANCE_CLAMPED;
            break;
    }
    alSourcei(m_sourceId, AL_DISTANCE_MODEL, distanceModel);
}

void AudioSource::AcquireSource() {
    if (m_sourceId != 0) {
        return; // Already acquired
    }
    
    m_sourceId = AudioManager::GetInstance().AcquireSource();
    if (m_sourceId != 0) {
        // Configure source
        SetVolume(m_volume);
        SetPitch(m_pitch);
        SetLoop(m_loop);
        Update3DAudio();
    }
}

void AudioSource::ReleaseSource() {
    if (m_sourceId == 0) {
        return;
    }
    
    Stop();
    AudioManager::GetInstance().ReleaseSource(m_sourceId);
    m_sourceId = 0;
}

ALenum AudioSource::GetOpenALFormat(Asset::AudioClip* clip) {
    if (!clip) {
        return AL_NONE;
    }
    
    int channels = clip->GetChannels();
    int bitsPerSample = clip->GetBitsPerSample();
    
    if (channels == 1) {
        if (bitsPerSample == 8) {
            return AL_FORMAT_MONO8;
        } else if (bitsPerSample == 16) {
            return AL_FORMAT_MONO16;
        }
    } else if (channels == 2) {
        if (bitsPerSample == 8) {
            return AL_FORMAT_STEREO8;
        } else if (bitsPerSample == 16) {
            return AL_FORMAT_STEREO16;
        }
    }
    
    // Unsupported format
    return AL_NONE;
}

} // namespace Audio
} // namespace Systems
} // namespace Engine
