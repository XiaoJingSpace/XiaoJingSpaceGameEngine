#pragma once

#include "Asset.h"
#include "TextureTypes.h"
#include "../Renderer/RenderAPI.h"
#include <memory>
#include <vector>

namespace Engine {
namespace Asset {

/**
 * @brief Unity-style texture asset
 * 
 * Supports:
 * - 2D textures, cubemaps, 2D array textures
 * - Texture compression formats (BC1-BC7, ASTC, etc.)
 * - Mipmap generation
 * - Texture import settings (Filter Mode, Wrap Mode, etc.)
 * - Resource reference counting
 */
class TextureAsset : public Asset {
public:
    struct ImportSettings {
        TextureFilterMode filterMode = TextureFilterMode::Bilinear;
        TextureWrapMode wrapModeU = TextureWrapMode::Repeat;
        TextureWrapMode wrapModeV = TextureWrapMode::Repeat;
        TextureWrapMode wrapModeW = TextureWrapMode::Repeat;
        bool generateMipmaps = true;
        int maxMipLevel = 0;  // 0 = auto
        bool sRGB = false;
        Renderer::TextureFormat format = Renderer::TextureFormat::RGBA8_UNORM;
        CompressionQuality compressionQuality = CompressionQuality::Normal;
    };

    TextureAsset();
    ~TextureAsset() override;

    // Unity API compatibility
    int width() const { return m_width; }
    int height() const { return m_height; }
    int depth() const { return m_depth; }
    Renderer::TextureFormat format() const { return m_format; }
    bool isReadable() const { return m_readable; }

    // Get render texture object
    Renderer::ITexture* GetRenderTexture() const { return m_renderTexture.get(); }

    // Set pixel data (for runtime modification)
    bool SetPixels(const void* data, int mipLevel = 0);
    void* GetPixels(int mipLevel = 0) const;

    // Apply import settings
    void Apply(bool updateMipmaps = true, bool makeNoLongerReadable = false);

    // Import settings
    const ImportSettings& GetImportSettings() const { return m_importSettings; }
    void SetImportSettings(const ImportSettings& settings) { m_importSettings = settings; }

    // Initialize texture from data
    bool Initialize(int width, int height, int depth, Renderer::TextureFormat format, const void* data = nullptr);

    // Asset type
    std::string GetAssetType() const override { return "Texture"; }

private:
    int m_width = 0;
    int m_height = 0;
    int m_depth = 1;
    Renderer::TextureFormat m_format = Renderer::TextureFormat::RGBA8_UNORM;
    bool m_readable = false;
    std::unique_ptr<Renderer::ITexture> m_renderTexture;
    std::vector<std::vector<uint8_t>> m_pixelData;  // Mipmap data
    ImportSettings m_importSettings;

    void CreateRenderTexture();
    void UpdateRenderTexture();
};

} // namespace Asset
} // namespace Engine
