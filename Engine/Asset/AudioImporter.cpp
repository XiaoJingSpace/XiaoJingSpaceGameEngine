#include "AudioImporter.h"
#include "AudioClip.h"
#include "../../Core/Log.h"
#include "../../Platform/PlatformManager.h"
#include <fstream>
#include <algorithm>
#include <cstring>
#include <vector>

// WAV file format structures
#pragma pack(push, 1)
struct WAVHeader {
    char chunkID[4];        // "RIFF"
    uint32_t chunkSize;     // File size - 8
    char format[4];         // "WAVE"
};

struct WAVChunk {
    char chunkID[4];
    uint32_t chunkSize;
};

struct WAVFormat {
    uint16_t audioFormat;    // 1 = PCM
    uint16_t numChannels;
    uint32_t sampleRate;
    uint32_t byteRate;
    uint16_t blockAlign;
    uint16_t bitsPerSample;
};
#pragma pack(pop)

namespace Engine {
namespace Asset {

AudioImporter::ImportResult AudioImporter::ImportFromFile(const std::string& filePath,
                                                          const AudioImportSettings& settings) {
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(filePath)) {
        return ImportResult(false, "File does not exist: " + filePath);
    }
    
    // Detect format
    std::string format = DetectFormat(filePath);
    if (format.empty()) {
        return ImportResult(false, "Unknown file format: " + filePath);
    }
    
    if (!IsFormatSupported(format)) {
        return ImportResult(false, "Format not supported: " + format);
    }
    
    // Import based on format
    if (format == "wav") {
        return ImportWAV(filePath, settings);
    } else if (format == "ogg") {
        return ImportOGG(filePath, settings);
    } else if (format == "mp3") {
        return ImportMP3(filePath, settings);
    }
    
    return ImportResult(false, "Unsupported format: " + format);
}

AudioImporter::ImportResult AudioImporter::ImportFromMemory(const void* data, size_t size,
                                                            const std::string& format,
                                                            const AudioImportSettings& settings) {
    if (!data || size == 0) {
        return ImportResult(false, "Invalid data");
    }
    
    if (!IsFormatSupported(format)) {
        return ImportResult(false, "Format not supported: " + format);
    }
    
    // Import based on format
    if (format == "wav") {
        return ImportWAVFromMemory(data, size, settings);
    }
    
    // Other formats would need memory-based importers
    return ImportResult(false, "Memory import not supported for format: " + format);
}

std::string AudioImporter::DetectFormat(const std::string& filePath) {
    size_t dotPos = filePath.find_last_of('.');
    if (dotPos == std::string::npos) {
        return "";
    }
    
    std::string ext = filePath.substr(dotPos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    return ext;
}

bool AudioImporter::IsFormatSupported(const std::string& format) {
    std::string lowerFormat = format;
    std::transform(lowerFormat.begin(), lowerFormat.end(), lowerFormat.begin(), ::tolower);
    
    return lowerFormat == "wav" || 
           lowerFormat == "ogg" || 
           lowerFormat == "mp3";
}

AudioImporter::ImportResult AudioImporter::ImportWAV(const std::string& filePath,
                                                     const AudioImportSettings& settings) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        return ImportResult(false, "Failed to open WAV file: " + filePath);
    }
    
    // Read WAV header
    WAVHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(WAVHeader));
    
    if (strncmp(header.chunkID, "RIFF", 4) != 0 || strncmp(header.format, "WAVE", 4) != 0) {
        return ImportResult(false, "Invalid WAV file: " + filePath);
    }
    
    // Read chunks
    WAVFormat fmt = {};
    std::vector<int16_t> samples;
    bool foundFmt = false;
    bool foundData = false;
    
    while (!file.eof() && !foundData) {
        WAVChunk chunk;
        file.read(reinterpret_cast<char*>(&chunk), sizeof(WAVChunk));
        
        if (strncmp(chunk.chunkID, "fmt ", 4) == 0) {
            file.read(reinterpret_cast<char*>(&fmt), std::min(sizeof(WAVFormat), static_cast<size_t>(chunk.chunkSize)));
            foundFmt = true;
            
            // Skip remaining bytes if chunk size is larger than format struct
            if (chunk.chunkSize > sizeof(WAVFormat)) {
                file.seekg(chunk.chunkSize - sizeof(WAVFormat), std::ios::cur);
            }
        } else if (strncmp(chunk.chunkID, "data", 4) == 0) {
            // Read audio data
            size_t dataSize = chunk.chunkSize;
            size_t sampleCount = dataSize / (fmt.bitsPerSample / 8) / fmt.numChannels;
            
            samples.resize(sampleCount * fmt.numChannels);
            file.read(reinterpret_cast<char*>(samples.data()), dataSize);
            
            foundData = true;
        } else {
            // Skip unknown chunks
            file.seekg(chunk.chunkSize, std::ios::cur);
        }
    }
    
    file.close();
    
    if (!foundFmt || !foundData) {
        return ImportResult(false, "Invalid WAV file structure: " + filePath);
    }
    
    // Create audio clip and load from file
    // AudioClip will handle parsing the WAV file
    auto audioClip = std::make_unique<AudioClip>();
    if (!audioClip->LoadFromFile(filePath)) {
        return ImportResult(false, "Failed to load audio clip: " + filePath);
    }
    
    // Note: For full import settings support (mono conversion, resampling, etc.),
    // we would need to:
    // 1. Decode audio data
    // 2. Apply transformations (mono, resample)
    // 3. Re-encode with new settings
    // This requires full audio processing pipeline
    
    // Apply import settings (basic)
    ApplyImportSettings(*audioClip, settings);
    
    ImportResult result(true);
    result.audioClip = std::move(audioClip);
    return result;
}

AudioImporter::ImportResult AudioImporter::ImportWAVFromMemory(const void* data, size_t size,
                                                               const AudioImportSettings& settings) {
    if (size < sizeof(WAVHeader)) {
        return ImportResult(false, "Invalid WAV data: too small");
    }
    
    const uint8_t* ptr = static_cast<const uint8_t*>(data);
    
    // Read WAV header
    WAVHeader header;
    std::memcpy(&header, ptr, sizeof(WAVHeader));
    ptr += sizeof(WAVHeader);
    size -= sizeof(WAVHeader);
    
    if (strncmp(header.chunkID, "RIFF", 4) != 0 || strncmp(header.format, "WAVE", 4) != 0) {
        return ImportResult(false, "Invalid WAV data");
    }
    
    // Parse chunks (simplified - would need full implementation)
    // For now, return error indicating memory import needs full implementation
    return ImportResult(false, "WAV memory import not fully implemented");
}

AudioImporter::ImportResult AudioImporter::ImportOGG(const std::string& filePath,
                                                     const AudioImportSettings& settings) {
    // OGG/Vorbis Import Framework (requires stb_vorbis library)
    // To enable OGG import:
    // 1. Link against stb_vorbis (single-header library)
    // 2. Include stb_vorbis header (#define STB_VORBIS_HEADER_ONLY, then #include "stb_vorbis.c")
    // 3. Open OGG file with stb_vorbis_open_filename
    // 4. Get audio info (channels, sample rate)
    // 5. Decode audio data to PCM
    // 6. Apply import settings (mono conversion, resampling)
    // 7. Create AudioClip and return
    
    /*
    // Framework code structure (commented out - requires stb_vorbis):
    
    #ifdef STB_VORBIS_AVAILABLE
    #define STB_VORBIS_HEADER_ONLY
    #include "stb_vorbis.c"
    
    int channels = 0;
    int sampleRate = 0;
    short* decodedData = nullptr;
    
    int samples = stb_vorbis_decode_filename(filePath.c_str(), &channels, &sampleRate, &decodedData);
    if (samples < 0) {
        return ImportResult(false, "Failed to decode OGG file: " + filePath);
    }
    
    // Convert to vector
    std::vector<int16_t> audioData(decodedData, decodedData + samples * channels);
    free(decodedData);
    
    // Apply mono conversion if needed
    if (settings.forceMono && channels > 1) {
        ConvertToMono(audioData, channels);
        channels = 1;
    }
    
    // Apply resampling if needed
    int targetSampleRate = settings.sampleRateOverride > 0 ? settings.sampleRateOverride : sampleRate;
    if (targetSampleRate != sampleRate) {
        Resample(audioData, sampleRate, targetSampleRate, channels);
        sampleRate = targetSampleRate;
    }
    
    // Create audio clip
    auto audioClip = std::make_unique<AudioClip>();
    audioClip->SetSampleRate(sampleRate);
    audioClip->SetChannels(channels);
    audioClip->SetData(audioData.data(), audioData.size() * sizeof(int16_t));
    
    // Apply import settings
    ApplyImportSettings(*audioClip, settings);
    
    audioClip->SetPath(filePath);
    
    ImportResult result(true);
    result.audioClip = std::move(audioClip);
    return result;
    
    #else
    */
    
    Core::Log::Warning("AudioImporter::ImportOGG: OGG import requires stb_vorbis library. "
                      "Include stb_vorbis.c and define STB_VORBIS_AVAILABLE to enable.");
    return ImportResult(false, "OGG import not available (stb_vorbis not linked)");
    // #endif
}

AudioImporter::ImportResult AudioImporter::ImportMP3(const std::string& filePath,
                                                     const AudioImportSettings& settings) {
    // MP3 Import Framework (requires MP3 decoder library)
    // To enable MP3 import:
    // Options:
    // 1. Use minimp3 (single-header library, similar to stb_vorbis)
    // 2. Use libmpg123 (more features, requires linking)
    // 3. Use FFmpeg (full-featured, larger dependency)
    //
    // Framework using minimp3:
    // 1. Include minimp3 header (#include "minimp3.h")
    // 2. Open MP3 file
    // 3. Read MP3 frames and decode to PCM
    // 4. Get audio info (channels, sample rate)
    // 5. Apply import settings (mono conversion, resampling)
    // 6. Create AudioClip and return
    
    /*
    // Framework code structure (commented out - requires minimp3):
    
    #ifdef MINIMP3_AVAILABLE
    #include "minimp3.h"
    
    // Read MP3 file
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        return ImportResult(false, "Failed to open MP3 file: " + filePath);
    }
    
    std::vector<uint8_t> mp3Data((std::istreambuf_iterator<char>(file)), 
                                 std::istreambuf_iterator<char>());
    file.close();
    
    mp3dec_t mp3d;
    mp3dec_init(&mp3d);
    
    mp3dec_frame_info_t info;
    std::vector<int16_t> audioData;
    
    // Decode MP3 frames
    size_t offset = 0;
    while (offset < mp3Data.size()) {
        int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
        int samples = mp3dec_decode_frame(&mp3d, mp3Data.data() + offset, 
                                         mp3Data.size() - offset, pcm, &info);
        if (samples == 0) break;
        
        size_t frameSize = samples * info.channels;
        audioData.insert(audioData.end(), pcm, pcm + frameSize);
        offset += info.frame_bytes;
    }
    
    int channels = info.channels;
    int sampleRate = info.hz;
    
    // Apply mono conversion if needed
    if (settings.forceMono && channels > 1) {
        ConvertToMono(audioData, channels);
        channels = 1;
    }
    
    // Apply resampling if needed
    int targetSampleRate = settings.sampleRateOverride > 0 ? settings.sampleRateOverride : sampleRate;
    if (targetSampleRate != sampleRate) {
        Resample(audioData, sampleRate, targetSampleRate, channels);
        sampleRate = targetSampleRate;
    }
    
    // Create audio clip
    auto audioClip = std::make_unique<AudioClip>();
    audioClip->SetSampleRate(sampleRate);
    audioClip->SetChannels(channels);
    audioClip->SetData(audioData.data(), audioData.size() * sizeof(int16_t));
    
    // Apply import settings
    ApplyImportSettings(*audioClip, settings);
    
    audioClip->SetPath(filePath);
    
    ImportResult result(true);
    result.audioClip = std::move(audioClip);
    return result;
    
    #else
    */
    
    Core::Log::Warning("AudioImporter::ImportMP3: MP3 import requires decoder library. "
                      "Options: minimp3 (single-header), libmpg123, or FFmpeg. "
                      "Link against chosen library and define MINIMP3_AVAILABLE (or equivalent) to enable.");
    return ImportResult(false, "MP3 import not available (MP3 decoder not linked)");
    // #endif
}

void AudioImporter::ApplyImportSettings(AudioClip& audioClip, const AudioImportSettings& settings) {
    // Apply compression format (if needed)
    // This would convert PCM to compressed format based on settings
    // For now, keep as PCM - AudioClip stores raw data
    
    // Set load type
    // This affects how the audio clip is stored/loaded
    // Implementation would be in AudioClip class
    
    // Note: Full implementation would require:
    // - AudioClip to support compression formats
    // - AudioClip to support load types (decompress on load, compressed in memory, streaming)
    // - Audio processing pipeline for format conversion
}

void AudioImporter::ConvertToMono(std::vector<int16_t>& samples, int channels) {
    if (channels <= 1) {
        return;
    }
    
    size_t sampleCount = samples.size() / channels;
    std::vector<int16_t> mono(sampleCount);
    
    for (size_t i = 0; i < sampleCount; ++i) {
        int32_t sum = 0;
        for (int c = 0; c < channels; ++c) {
            sum += samples[i * channels + c];
        }
        mono[i] = static_cast<int16_t>(sum / channels);
    }
    
    samples = std::move(mono);
}

void AudioImporter::Resample(std::vector<int16_t>& samples, int originalRate, int targetRate, int channels) {
    if (originalRate == targetRate) {
        return;
    }
    
    // Simple linear resampling
    // In production, use proper resampling algorithm (e.g., sinc interpolation)
    double ratio = static_cast<double>(targetRate) / originalRate;
    size_t newSampleCount = static_cast<size_t>(samples.size() * ratio);
    
    std::vector<int16_t> resampled(newSampleCount);
    
    for (size_t i = 0; i < newSampleCount; ++i) {
        double srcIndex = i / ratio;
        size_t srcIdx0 = static_cast<size_t>(srcIndex);
        size_t srcIdx1 = std::min(srcIdx0 + 1, samples.size() - 1);
        double t = srcIndex - srcIdx0;
        
        // Linear interpolation
        int16_t sample0 = samples[srcIdx0];
        int16_t sample1 = samples[srcIdx1];
        resampled[i] = static_cast<int16_t>(sample0 + (sample1 - sample0) * t);
    }
    
    samples = std::move(resampled);
}

} // namespace Asset
} // namespace Engine
