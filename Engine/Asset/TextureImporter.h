#pragma once

#include "TextureAsset.h"
#include <string>
#include <memory>
#include <vector>

namespace Engine {
namespace Asset {

/**
 * @brief Texture importer
 * 
 * Supported formats:
 * - PNG, JPEG, BMP, TGA, HDR, EXR
 * - DDS (DirectDraw Surface)
 * - KTX (Khronos Texture)
 * - Automatic format detection and conversion
 */
class TextureImporter {
public:
    struct ImportResult {
        bool success = false;
        std::string errorMessage;
        std::unique_ptr<TextureAsset> texture;
    };

    // Import from file
    static ImportResult ImportFromFile(const std::string& filePath, 
                                       const TextureAsset::ImportSettings& settings = TextureAsset::ImportSettings());

    // Import from memory
    static ImportResult ImportFromMemory(const void* data, size_t size,
                                        const TextureAsset::ImportSettings& settings = TextureAsset::ImportSettings());

    // Generate mipmaps
    static void GenerateMipmaps(std::vector<std::vector<uint8_t>>& mipChain,
                                int width, int height, Renderer::TextureFormat format);

    // Format conversion
    static bool ConvertFormat(const void* srcData, void* dstData,
                             int width, int height,
                             Renderer::TextureFormat srcFormat, Renderer::TextureFormat dstFormat);

private:
    // Load with stb_image (for common formats)
    static bool LoadWithSTB(const std::string& filePath, TextureAsset& texture);

    // Load with gli (for DDS/KTX)
    static bool LoadWithGLI(const std::string& filePath, TextureAsset& texture);

    // Detect file format from extension
    static std::string DetectFormat(const std::string& filePath);
};

} // namespace Asset
} // namespace Engine
