#pragma once

#include "../../Core/Component/Component.h"
#include "../../Asset/AudioClip.h"
#include "../../Core/Math/Vector3d.h"
#include <cstdint>

// Forward declaration for OpenAL
typedef unsigned int ALenum;

namespace Engine {
namespace Systems {
namespace Audio {

/**
 * @brief Audio Source Component
 * 
 * Unity-style AudioSource component for playing audio clips.
 * Supports 3D spatial audio and various playback settings.
 */
class AudioSource : public Core::Component {
public:
    AudioSource();
    ~AudioSource() override;
    
    /**
     * @brief Set audio clip to play
     */
    void SetClip(Asset::AudioClip* clip);
    
    /**
     * @brief Get audio clip
     */
    Asset::AudioClip* GetClip() const { return m_clip; }
    
    /**
     * @brief Play the audio clip
     */
    void Play();
    
    /**
     * @brief Stop playback
     */
    void Stop();
    
    /**
     * @brief Pause playback
     */
    void Pause();
    
    /**
     * @brief Resume playback
     */
    void UnPause();
    
    /**
     * @brief Check if playing
     */
    bool IsPlaying() const { return m_playing; }
    
    /**
     * @brief Set volume (0.0 to 1.0)
     */
    void SetVolume(float volume);
    float GetVolume() const { return m_volume; }
    
    /**
     * @brief Set pitch (1.0 = normal, 2.0 = double speed)
     */
    void SetPitch(float pitch);
    float GetPitch() const { return m_pitch; }
    
    /**
     * @brief Set loop mode
     */
    void SetLoop(bool loop);
    bool GetLoop() const { return m_loop; }
    
    /**
     * @brief Set 3D spatial audio enabled
     */
    void SetSpatialBlend(float blend); // 0.0 = 2D, 1.0 = 3D
    float GetSpatialBlend() const { return m_spatialBlend; }
    
    /**
     * @brief Set min/max distance for 3D audio
     */
    void SetMinDistance(float distance);
    void SetMaxDistance(float distance);
    float GetMinDistance() const { return m_minDistance; }
    float GetMaxDistance() const { return m_maxDistance; }
    
    /**
     * @brief Set doppler level
     */
    void SetDopplerLevel(float level);
    float GetDopplerLevel() const { return m_dopplerLevel; }
    
    /**
     * @brief Set rolloff mode
     */
    enum class RolloffMode {
        Logarithmic,
        Linear,
        Custom
    };
    void SetRolloffMode(RolloffMode mode);
    RolloffMode GetRolloffMode() const { return m_rolloffMode; }
    
    /**
     * @brief Update audio source (called every frame)
     */
    void Update(double deltaTime);

protected:
    void OnEnable() override;
    void OnDisable() override;
    void OnDestroy() override;

private:
    Asset::AudioClip* m_clip = nullptr;
    uint32_t m_sourceId = 0;  // OpenAL source ID
    
    bool m_playing = false;
    bool m_paused = false;
    bool m_loop = false;
    
    float m_volume = 1.0f;
    float m_pitch = 1.0f;
    float m_spatialBlend = 0.0f;  // 0 = 2D, 1 = 3D
    
    // 3D audio settings
    float m_minDistance = 1.0f;
    float m_maxDistance = 500.0f;
    float m_dopplerLevel = 1.0f;
    RolloffMode m_rolloffMode = RolloffMode::Logarithmic;
    
    // Update 3D audio position
    void Update3DAudio();
    
    // Acquire/release audio source
    void AcquireSource();
    void ReleaseSource();
    
    // Get OpenAL format from AudioClip
    static ALenum GetOpenALFormat(Asset::AudioClip* clip);
};

} // namespace Audio
} // namespace Systems
} // namespace Engine
