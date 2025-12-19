#pragma once

#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include <vector>
#include <cstdint>

namespace Engine {
namespace Systems {
namespace Audio {

/**
 * @brief Audio Manager
 * 
 * Manages audio system (OpenAL integration)
 */
class AudioManager {
public:
    static AudioManager& GetInstance();
    
    /**
     * @brief Initialize audio system
     */
    bool Initialize();
    
    /**
     * @brief Shutdown audio system
     */
    void Shutdown();
    
    /**
     * @brief Update audio system (call every frame)
     */
    void Update();
    
    /**
     * @brief Acquire audio source
     */
    uint32_t AcquireSource();
    
    /**
     * @brief Release audio source
     */
    void ReleaseSource(uint32_t sourceId);
    
    /**
     * @brief Set listener transform
     */
    void SetListenerTransform(const Math::Vector3d& position, const Math::Quaterniond& rotation);
    
    /**
     * @brief Set master volume
     */
    void SetMasterVolume(float volume);
    float GetMasterVolume() const { return m_masterVolume; }
    
    /**
     * @brief Check if initialized
     */
    bool IsInitialized() const { return m_initialized; }

private:
    AudioManager() = default;
    ~AudioManager() = default;
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;
    
    bool m_initialized = false;
    float m_masterVolume = 1.0f;
    
    // OpenAL context and device (void* to avoid header dependency)
    void* m_alDevice = nullptr;
    void* m_alContext = nullptr;
    
    // Audio sources pool
    std::vector<uint32_t> m_availableSources;
    std::vector<uint32_t> m_usedSources;
    
    static const uint32_t MAX_SOURCES = 32;
};

} // namespace Audio
} // namespace Systems
} // namespace Engine
