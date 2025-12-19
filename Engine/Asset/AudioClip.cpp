#include "AudioClip.h"
#include "../Platform/PlatformManager.h"
#include "../../Core/Log.h"
#include <fstream>
#include <algorithm>
#include <cstring>
#include <cstdint>

namespace Engine {
namespace Asset {

AudioClip::AudioClip() {
}

AudioClip::~AudioClip() {
}

bool AudioClip::LoadFromFile(const std::string& filePath) {
    SetPath(filePath);
    
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(filePath)) {
        return false;
    }
    
    // Read file
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    m_data.resize(fileSize);
    file.read(reinterpret_cast<char*>(m_data.data()), fileSize);
    file.close();
    
    // Detect audio type from extension
    std::string ext = filePath.substr(filePath.find_last_of('.') + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == "wav") {
        m_audioType = AudioType::WAV;
        ParseWAVHeader();
    } else if (ext == "ogg") {
        m_audioType = AudioType::OGGVORBIS;
        ParseOGGHeader();
    } else if (ext == "mp3") {
        m_audioType = AudioType::MPEG;
        // TODO: Parse MP3 header
    } else if (ext == "aiff" || ext == "aif") {
        m_audioType = AudioType::AIFF;
        // TODO: Parse AIFF header
    }
    
    SetLoaded(true);
    return true;
}

bool AudioClip::LoadFromMemory(const void* data, size_t size, AudioType type) {
    m_data.resize(size);
    std::memcpy(m_data.data(), data, size);
    m_audioType = type;
    SetLoaded(true);
    return true;
}

float AudioClip::GetLength() const {
    if (m_frequency == 0) return 0.0f;
    
    // Calculate length: (data size) / (channels * frequency * bytes per sample)
    int bytesPerSample = m_bitsPerSample / 8;
    float length = static_cast<float>(m_data.size()) / 
                   (static_cast<float>(m_channels) * static_cast<float>(m_frequency) * static_cast<float>(bytesPerSample));
    return length;
}

void AudioClip::ParseWAVHeader() {
    if (m_data.size() < 44) {
        Core::Log::Warning("AudioClip: WAV file too small to contain header");
        return;
    }
    
    // Check RIFF header
    if (std::memcmp(m_data.data(), "RIFF", 4) != 0) {
        Core::Log::Warning("AudioClip: Invalid WAV file (missing RIFF header)");
        return;
    }
    
    // Check WAVE format
    if (std::memcmp(m_data.data() + 8, "WAVE", 4) != 0) {
        Core::Log::Warning("AudioClip: Invalid WAV file (missing WAVE format)");
        return;
    }
    
    // Find fmt chunk
    size_t offset = 12;
    bool foundFmt = false;
    
    while (offset + 8 < m_data.size()) {
        char chunkId[4];
        std::memcpy(chunkId, m_data.data() + offset, 4);
        uint32_t chunkSize;
        std::memcpy(&chunkSize, m_data.data() + offset + 4, 4);
        
        if (std::memcmp(chunkId, "fmt ", 4) == 0) {
            foundFmt = true;
            
            // Parse fmt chunk
            if (offset + 20 <= m_data.size()) {
                uint16_t audioFormat;
                std::memcpy(&audioFormat, m_data.data() + offset + 8, 2);
                
                std::memcpy(&m_channels, m_data.data() + offset + 10, 2);
                std::memcpy(&m_frequency, m_data.data() + offset + 12, 4);
                
                uint32_t byteRate;
                std::memcpy(&byteRate, m_data.data() + offset + 16, 4);
                
                uint16_t blockAlign;
                std::memcpy(&blockAlign, m_data.data() + offset + 18, 2);
                
                if (offset + 22 <= m_data.size()) {
                    std::memcpy(&m_bitsPerSample, m_data.data() + offset + 20, 2);
                }
            }
            break;
        }
        
        offset += 8 + chunkSize;
        if (chunkSize % 2 == 1) {
            offset++;  // Align to word boundary
        }
    }
    
    if (!foundFmt) {
        Core::Log::Warning("AudioClip: WAV file missing fmt chunk");
    }
}

void AudioClip::ParseOGGHeader() {
    // TODO: Implement OGG Vorbis header parsing
    // This requires integrating libvorbis or stb_vorbis
    // For now, use default values
    Core::Log::Warning("AudioClip: OGG header parsing not yet implemented, using defaults");
    m_channels = 2;
    m_frequency = 44100;
    m_bitsPerSample = 16;
}

} // namespace Asset
} // namespace Engine
