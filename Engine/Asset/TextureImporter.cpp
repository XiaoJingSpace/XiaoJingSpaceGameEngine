#include "TextureImporter.h"
#include "../Platform/PlatformManager.h"
#include "../../Core/Log.h"
#include <fstream>
#include <algorithm>
#include <cstring>

// stb_image implementation
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STB_IMAGE_WRITE_STATIC
#include "../../../ThirdParty/bullet3/examples/ThirdPartyLibs/stb_image/stb_image.h"
#include "../../../ThirdParty/bullet3/examples/ThirdPartyLibs/stb_image/stb_image_write.h"

namespace Engine {
namespace Asset {

TextureImporter::ImportResult TextureImporter::ImportFromFile(
    const std::string& filePath,
    const TextureAsset::ImportSettings& settings) {
    
    ImportResult result;

    // Check if file exists
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(filePath)) {
        result.errorMessage = "File not found: " + filePath;
        return result;
    }

    // Detect format
    std::string format = DetectFormat(filePath);

    // Create texture asset
    auto texture = std::make_unique<TextureAsset>();
    texture->SetPath(filePath);
    texture->SetImportSettings(settings);

    // Try loading with appropriate loader
    bool loaded = false;
    if (format == "dds" || format == "ktx") {
        loaded = LoadWithGLI(filePath, *texture);
    } else {
        loaded = LoadWithSTB(filePath, *texture);
    }

    if (!loaded) {
        result.errorMessage = "Failed to load texture: " + filePath;
        return result;
    }

    result.success = true;
    result.texture = std::move(texture);
    return result;
}

TextureImporter::ImportResult TextureImporter::ImportFromMemory(
    const void* data,
    size_t size,
    const TextureAsset::ImportSettings& settings) {
    
    ImportResult result;
    
    if (!data || size == 0) {
        result.errorMessage = "Invalid memory data";
        return result;
    }
    
    // Detect format from data header
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    
    // Check for common image formats
    bool isPNG = (size >= 8 && bytes[0] == 0x89 && bytes[1] == 0x50 && bytes[2] == 0x4E && bytes[3] == 0x47);
    bool isJPEG = (size >= 2 && bytes[0] == 0xFF && bytes[1] == 0xD8);
    bool isBMP = (size >= 2 && bytes[0] == 0x42 && bytes[1] == 0x4D);
    bool isTGA = false;  // TGA detection is more complex
    bool isHDR = (size >= 10 && std::strncmp(reinterpret_cast<const char*>(bytes), "#?RADIANCE", 10) == 0);
    
    // Create texture asset
    auto texture = std::make_unique<TextureAsset>();
    texture->SetImportSettings(settings);
    
    // Load using stb_image for memory data
    int width, height, channels;
    unsigned char* imageData = stbi_load_from_memory(bytes, static_cast<int>(size), &width, &height, &channels, 4);
    
    if (!imageData) {
        // Try HDR loading
        if (isHDR) {
            float* hdrData = stbi_loadf_from_memory(bytes, static_cast<int>(size), &width, &height, &channels, 4);
            if (hdrData) {
                // Convert HDR to RGBA8 (simplified - full implementation would preserve HDR)
                size_t pixelCount = width * height * 4;
                std::vector<uint8_t> rgba8Data(pixelCount);
                for (size_t i = 0; i < pixelCount; ++i) {
                    rgba8Data[i] = static_cast<uint8_t>(std::min(255.0f, std::max(0.0f, hdrData[i] * 255.0f)));
                }
                
                bool success = texture->Initialize(width, height, 1, Renderer::TextureFormat::RGBA8_UNORM, rgba8Data.data());
                stbi_image_free(hdrData);
                
                if (success) {
                    result.success = true;
                    result.texture = std::move(texture);
                } else {
                    result.errorMessage = "Failed to initialize texture from HDR data";
                }
                return result;
            }
        }
        
        result.errorMessage = "Failed to load texture from memory: " + std::string(stbi_failure_reason());
        return result;
    }
    
    // Initialize texture with loaded data
    bool success = texture->Initialize(width, height, 1, Renderer::TextureFormat::RGBA8_UNORM, imageData);
    stbi_image_free(imageData);
    
    if (!success) {
        result.errorMessage = "Failed to initialize texture asset from memory data";
        return result;
    }
    
    result.success = true;
    result.texture = std::move(texture);
    return result;
}

void TextureImporter::GenerateMipmaps(
    std::vector<std::vector<uint8_t>>& mipChain,
    int width,
    int height,
    Renderer::TextureFormat format) {
    
    if (mipChain.empty()) {
        return;  // No base mip level
    }
    
    // Calculate bytes per pixel
    size_t bytesPerPixel = 4;  // Default to RGBA8
    switch (format) {
        case Renderer::TextureFormat::R8_UNORM:
        case Renderer::TextureFormat::R8_UINT:
            bytesPerPixel = 1;
            break;
        case Renderer::TextureFormat::RG8_UNORM:
        case Renderer::TextureFormat::RG8_UINT:
            bytesPerPixel = 2;
            break;
        case Renderer::TextureFormat::RGB8_UNORM:
        case Renderer::TextureFormat::RGB8_SRGB:
            bytesPerPixel = 3;
            break;
        case Renderer::TextureFormat::RGBA8_UNORM:
        case Renderer::TextureFormat::RGBA8_SRGB:
        default:
            bytesPerPixel = 4;
            break;
    }
    
    int currentWidth = width;
    int currentHeight = height;
    const uint8_t* sourceData = mipChain[0].data();
    
    // Generate mipmaps until we reach 1x1
    while (currentWidth > 1 || currentHeight > 1) {
        int nextWidth = std::max(1, currentWidth / 2);
        int nextHeight = std::max(1, currentHeight / 2);
        
        size_t nextSize = nextWidth * nextHeight * bytesPerPixel;
        std::vector<uint8_t> nextMip(nextSize);
        
        // Box filter downsampling
        for (int y = 0; y < nextHeight; ++y) {
            for (int x = 0; x < nextWidth; ++x) {
                // Sample 2x2 region from source
                int srcX0 = x * 2;
                int srcY0 = y * 2;
                int srcX1 = std::min(srcX0 + 1, currentWidth - 1);
                int srcY1 = std::min(srcY0 + 1, currentHeight - 1);
                
                // Average the 2x2 samples
                for (size_t c = 0; c < bytesPerPixel; ++c) {
                    uint32_t sum = 0;
                    sum += sourceData[(srcY0 * currentWidth + srcX0) * bytesPerPixel + c];
                    sum += sourceData[(srcY0 * currentWidth + srcX1) * bytesPerPixel + c];
                    sum += sourceData[(srcY1 * currentWidth + srcX0) * bytesPerPixel + c];
                    sum += sourceData[(srcY1 * currentWidth + srcX1) * bytesPerPixel + c];
                    
                    nextMip[(y * nextWidth + x) * bytesPerPixel + c] = static_cast<uint8_t>(sum / 4);
                }
            }
        }
        
        mipChain.push_back(std::move(nextMip));
        sourceData = mipChain.back().data();
        currentWidth = nextWidth;
        currentHeight = nextHeight;
    }
}

bool TextureImporter::ConvertFormat(
    const void* srcData,
    void* dstData,
    int width,
    int height,
    Renderer::TextureFormat srcFormat,
    Renderer::TextureFormat dstFormat) {
    
    if (!srcData || !dstData || width <= 0 || height <= 0) {
        return false;
    }
    
    // Simple format conversion - supports common conversions
    // Full implementation would support all format combinations
    
    int pixelCount = width * height;
    const uint8_t* src = static_cast<const uint8_t*>(srcData);
    uint8_t* dst = static_cast<uint8_t*>(dstData);
    
    // RGBA8 to RGB8
    if (srcFormat == Renderer::TextureFormat::RGBA8_UNORM && 
        dstFormat == Renderer::TextureFormat::RGB8_UNORM) {
        for (int i = 0; i < pixelCount; ++i) {
            dst[i * 3 + 0] = src[i * 4 + 0];
            dst[i * 3 + 1] = src[i * 4 + 1];
            dst[i * 3 + 2] = src[i * 4 + 2];
        }
        return true;
    }
    
    // RGB8 to RGBA8
    if (srcFormat == Renderer::TextureFormat::RGB8_UNORM && 
        dstFormat == Renderer::TextureFormat::RGBA8_UNORM) {
        for (int i = 0; i < pixelCount; ++i) {
            dst[i * 4 + 0] = src[i * 3 + 0];
            dst[i * 4 + 1] = src[i * 3 + 1];
            dst[i * 4 + 2] = src[i * 3 + 2];
            dst[i * 4 + 3] = 255;  // Full alpha
        }
        return true;
    }
    
    // RGBA8 to R8 (grayscale)
    if (srcFormat == Renderer::TextureFormat::RGBA8_UNORM && 
        dstFormat == Renderer::TextureFormat::R8_UNORM) {
        for (int i = 0; i < pixelCount; ++i) {
            // Convert to grayscale using standard weights
            uint8_t gray = static_cast<uint8_t>(
                0.299f * src[i * 4 + 0] + 
                0.587f * src[i * 4 + 1] + 
                0.114f * src[i * 4 + 2]
            );
            dst[i] = gray;
        }
        return true;
    }
    
    // Same format - just copy
    if (srcFormat == dstFormat) {
        // Helper function to calculate bytes per pixel
        auto GetBytesPerPixel = [](Renderer::TextureFormat fmt) -> size_t {
            switch (fmt) {
                case Renderer::TextureFormat::R8_UNORM:
                case Renderer::TextureFormat::R8_SNORM:
                case Renderer::TextureFormat::R8_UINT:
                case Renderer::TextureFormat::R8_SINT:
                    return 1;
                case Renderer::TextureFormat::RG8_UNORM:
                case Renderer::TextureFormat::RG8_SNORM:
                case Renderer::TextureFormat::RG8_UINT:
                case Renderer::TextureFormat::RG8_SINT:
                case Renderer::TextureFormat::R16_UNORM:
                case Renderer::TextureFormat::R16_SNORM:
                case Renderer::TextureFormat::R16_UINT:
                case Renderer::TextureFormat::R16_SINT:
                case Renderer::TextureFormat::R16_FLOAT:
                    return 2;
                case Renderer::TextureFormat::RGB8_UNORM:
                case Renderer::TextureFormat::RGB8_SRGB:
                case Renderer::TextureFormat::RGB8_SNORM:
                    return 3;
                case Renderer::TextureFormat::RGBA8_UNORM:
                case Renderer::TextureFormat::RGBA8_SRGB:
                case Renderer::TextureFormat::RGBA8_SNORM:
                case Renderer::TextureFormat::RGBA8_UINT:
                case Renderer::TextureFormat::RGBA8_SINT:
                default:
                    return 4;
            }
        };
        
        size_t srcSize = pixelCount * GetBytesPerPixel(srcFormat);
        size_t dstSize = pixelCount * GetBytesPerPixel(dstFormat);
        std::memcpy(dst, src, std::min(srcSize, dstSize));
        return true;
    }
    
    // Unsupported conversion
    Core::Log::WarningFmt("Unsupported format conversion from %d to %d", 
                         static_cast<int>(srcFormat), static_cast<int>(dstFormat));
    return false;
}
    switch (format) {
        case Renderer::TextureFormat::R8_UNORM:
        case Renderer::TextureFormat::R8_SNORM:
        case Renderer::TextureFormat::R8_UINT:
        case Renderer::TextureFormat::R8_SINT:
            return 1;
        case Renderer::TextureFormat::RG8_UNORM:
        case Renderer::TextureFormat::RG8_SNORM:
        case Renderer::TextureFormat::RG8_UINT:
        case Renderer::TextureFormat::RG8_SINT:
        case Renderer::TextureFormat::R16_UNORM:
        case Renderer::TextureFormat::R16_SNORM:
        case Renderer::TextureFormat::R16_UINT:
        case Renderer::TextureFormat::R16_SINT:
        case Renderer::TextureFormat::R16_FLOAT:
            return 2;
        case Renderer::TextureFormat::RGB8_UNORM:
        case Renderer::TextureFormat::RGB8_SRGB:
        case Renderer::TextureFormat::RGB8_SNORM:
            return 3;
        case Renderer::TextureFormat::RGBA8_UNORM:
        case Renderer::TextureFormat::RGBA8_SRGB:
        case Renderer::TextureFormat::RGBA8_SNORM:
        case Renderer::TextureFormat::RGBA8_UINT:
        case Renderer::TextureFormat::RGBA8_SINT:
        default:
            return 4;
    }
}

bool TextureImporter::LoadWithSTB(const std::string& filePath, TextureAsset& texture) {
    int width, height, channels;
    
    // Load image with stb_image
    // Request RGBA format (4 channels)
    unsigned char* data = stbi_load(filePath.c_str(), &width, &height, &channels, 4);
    
    if (!data) {
        Core::Log::ErrorFmt("Failed to load texture with stb_image: %s", stbi_failure_reason());
        return false;
    }
    
    // Determine texture format
    // Note: When req_comp=4, stb_image always returns RGBA format (4 channels)
    // regardless of the original image format. The 'channels' parameter tells us
    // what the original format was, but the data is always RGBA.
    Renderer::TextureFormat format = Renderer::TextureFormat::RGBA8_UNORM;
    
    // Initialize texture with loaded data
    // Data is always RGBA format (4 channels) when req_comp=4
    bool success = texture.Initialize(width, height, 1, format, data);
    
    // Free stb_image data
    stbi_image_free(data);
    
    if (!success) {
        Core::Log::ErrorFmt("Failed to initialize texture asset from loaded data: %s", filePath.c_str());
        return false;
    }
    
    return true;
}

bool TextureImporter::LoadWithGLI(const std::string& filePath, TextureAsset& texture) {
    // TODO: Implement gli loading for DDS/KTX
    // This requires integrating gli library
    return false;
}

std::string TextureImporter::DetectFormat(const std::string& filePath) {
    size_t dotPos = filePath.find_last_of('.');
    if (dotPos == std::string::npos) {
        return "";
    }

    std::string ext = filePath.substr(dotPos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    return ext;
}

} // namespace Asset
} // namespace Engine
