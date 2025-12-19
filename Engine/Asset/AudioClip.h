#pragma once

#include "Asset.h"
#include <string>
#include <vector>
#include <cstdint>

namespace Engine {
namespace Asset {

/**
 * @brief Audio Clip Asset
 * 
 * Unity-style audio clip resource
 */
class AudioClip : public Asset {
public:
    enum class AudioType {
        OGGVORBIS,
        MPEG,
        WAV,
        AIFF
    };
    
    AudioClip();
    ~AudioClip() override;
    
    /**
     * @brief Load audio data from file
     */
    bool LoadFromFile(const std::string& filePath);
    
    /**
     * @brief Load audio data from memory
     */
    bool LoadFromMemory(const void* data, size_t size, AudioType type);
    
    /**
     * @brief Get audio data
     */
    const std::vector<uint8_t>& GetData() const { return m_data; }
    
    /**
     * @brief Get audio format
     */
    int GetChannels() const { return m_channels; }
    int GetFrequency() const { return m_frequency; }
    int GetBitsPerSample() const { return m_bitsPerSample; }
    
    /**
     * @brief Get length in seconds
     */
    float GetLength() const;
    
    /**
     * @brief Get audio type
     */
    AudioType GetAudioType() const { return m_audioType; }
    
    /**
     * @brief Get sample rate (frequency)
     */
    int GetSampleRate() const { return m_frequency; }
    
    /**
     * @brief Get data size in bytes
     */
    size_t GetDataSize() const { return m_data.size(); }
    
    /**
     * @brief Get OpenAL buffer ID (for internal use)
     */
    uint32_t GetOpenALBuffer() const { return m_openALBuffer; }
    
    /**
     * @brief Set OpenAL buffer ID (for internal use)
     */
    void SetOpenALBuffer(uint32_t bufferId) { m_openALBuffer = bufferId; }
    
    /**
     * @brief Asset type
     */
    std::string GetAssetType() const override { return "AudioClip"; }

private:
    std::vector<uint8_t> m_data;
    int m_channels = 2;
    int m_frequency = 44100;
    int m_bitsPerSample = 16;
    AudioType m_audioType = AudioType::WAV;
    uint32_t m_openALBuffer = 0;  // OpenAL buffer ID
    
    // Parse audio file headers
    void ParseWAVHeader();
    void ParseOGGHeader();
};

} // namespace Asset
} // namespace Engine
