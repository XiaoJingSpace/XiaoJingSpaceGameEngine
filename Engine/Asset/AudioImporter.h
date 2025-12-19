#pragma once

#include "AudioClip.h"
#include <string>
#include <memory>

namespace Engine {
namespace Asset {

/**
 * @brief Audio Import Settings
 */
struct AudioImportSettings {
    // Force mono (convert stereo to mono)
    bool forceMono = false;
    
    // Compression format
    enum class CompressionFormat {
        PCM,        // Uncompressed PCM
        Vorbis,     // OGG Vorbis compression
        ADPCM      // ADPCM compression
    };
    CompressionFormat compressionFormat = CompressionFormat::PCM;
    
    // Quality (0.0 to 1.0, for compressed formats)
    float quality = 0.5f;
    
    // Load type
    enum class LoadType {
        DecompressOnLoad,   // Decompress audio on load
        CompressedInMemory, // Keep compressed in memory
        Streaming          // Stream from disk
    };
    LoadType loadType = LoadType::DecompressOnLoad;
    
    // Sample rate override (0 = use original)
    int sampleRateOverride = 0;
    
    // Default constructor
    AudioImportSettings() = default;
};

/**
 * @brief Audio Importer
 * 
 * Imports audio files from various formats.
 * Supported formats:
 * - WAV - Full support
 * - OGG/Vorbis - Requires stb_vorbis library
 * - MP3 - Requires decoder library (placeholder)
 */
class AudioImporter {
public:
    /**
     * @brief Import result
     */
    struct ImportResult {
        bool success = false;
        std::string errorMessage;
        std::unique_ptr<AudioClip> audioClip;
        
        ImportResult() = default;
        ImportResult(bool s, const std::string& msg = "")
            : success(s), errorMessage(msg) {}
    };
    
    /**
     * @brief Import audio from file
     * @param filePath Path to audio file
     * @param settings Import settings
     * @return Import result
     */
    static ImportResult ImportFromFile(const std::string& filePath,
                                       const AudioImportSettings& settings = AudioImportSettings());
    
    /**
     * @brief Import audio from memory
     * @param data Audio data
     * @param size Data size
     * @param format File format (e.g., "wav", "ogg", "mp3")
     * @param settings Import settings
     * @return Import result
     */
    static ImportResult ImportFromMemory(const void* data, size_t size, const std::string& format,
                                        const AudioImportSettings& settings = AudioImportSettings());
    
    /**
     * @brief Detect file format from extension
     * @param filePath File path
     * @return Format string (e.g., "wav", "ogg", "mp3")
     */
    static std::string DetectFormat(const std::string& filePath);
    
    /**
     * @brief Check if format is supported
     * @param format Format string
     * @return true if supported
     */
    static bool IsFormatSupported(const std::string& format);

private:
    // Import WAV format
    static ImportResult ImportWAV(const std::string& filePath, const AudioImportSettings& settings);
    
    // Import WAV from memory
    static ImportResult ImportWAVFromMemory(const void* data, size_t size, const AudioImportSettings& settings);
    
    // Import OGG/Vorbis format
    static ImportResult ImportOGG(const std::string& filePath, const AudioImportSettings& settings);
    
    // Import MP3 format (placeholder)
    static ImportResult ImportMP3(const std::string& filePath, const AudioImportSettings& settings);
    
    // Apply import settings to audio clip
    static void ApplyImportSettings(AudioClip& audioClip, const AudioImportSettings& settings);
    
    // Convert to mono if needed
    static void ConvertToMono(std::vector<int16_t>& samples, int channels);
    
    // Resample audio
    static void Resample(std::vector<int16_t>& samples, int originalRate, int targetRate, int channels);
};

} // namespace Asset
} // namespace Engine
