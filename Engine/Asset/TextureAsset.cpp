#include "TextureAsset.h"
#include "../Renderer/RenderAPI.h"
#include "../Application/Application.h"
#include <cstring>
#include <algorithm>

namespace Engine {
namespace Asset {

TextureAsset::TextureAsset() {
}

TextureAsset::~TextureAsset() {
}

// Helper function to calculate bytes per pixel for a format
static size_t GetBytesPerPixel(Renderer::TextureFormat format) {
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
        case Renderer::TextureFormat::RG16_UNORM:
        case Renderer::TextureFormat::RG16_SNORM:
        case Renderer::TextureFormat::RG16_UINT:
        case Renderer::TextureFormat::RG16_SINT:
        case Renderer::TextureFormat::RG16_FLOAT:
        case Renderer::TextureFormat::R32_UINT:
        case Renderer::TextureFormat::R32_SINT:
        case Renderer::TextureFormat::R32_FLOAT:
            return 4;
        case Renderer::TextureFormat::RGB16_UNORM:
        case Renderer::TextureFormat::RGB16_SNORM:
        case Renderer::TextureFormat::RGB16_FLOAT:
            return 6;
        case Renderer::TextureFormat::RGBA16_UNORM:
        case Renderer::TextureFormat::RGBA16_SNORM:
        case Renderer::TextureFormat::RGBA16_UINT:
        case Renderer::TextureFormat::RGBA16_SINT:
        case Renderer::TextureFormat::RGBA16_FLOAT:
        case Renderer::TextureFormat::RG32_UINT:
        case Renderer::TextureFormat::RG32_SINT:
        case Renderer::TextureFormat::RG32_FLOAT:
            return 8;
        case Renderer::TextureFormat::RGB32_UINT:
        case Renderer::TextureFormat::RGB32_SINT:
        case Renderer::TextureFormat::RGB32_FLOAT:
            return 12;
        case Renderer::TextureFormat::RGBA32_UINT:
        case Renderer::TextureFormat::RGBA32_SINT:
        case Renderer::TextureFormat::RGBA32_FLOAT:
            return 16;
        default:
            // Default to RGBA8
            return 4;
    }
}

bool TextureAsset::Initialize(int width, int height, int depth, Renderer::TextureFormat format, const void* data) {
    m_width = width;
    m_height = height;
    m_depth = depth;
    m_format = format;
    m_readable = (data != nullptr);

    // Store pixel data if provided
    if (data && m_readable) {
        // Calculate data size based on format
        size_t pixelSize = GetBytesPerPixel(format);
        size_t dataSize = width * height * depth * pixelSize;
        
        m_pixelData.resize(1);
        m_pixelData[0].resize(dataSize);
        std::memcpy(m_pixelData[0].data(), data, dataSize);
    }

    CreateRenderTexture();
    return true;
}

bool TextureAsset::SetPixels(const void* data, int mipLevel) {
    if (!m_readable) {
        return false;
    }

    if (mipLevel < 0 || mipLevel >= static_cast<int>(m_pixelData.size())) {
        return false;
    }

    // Calculate expected data size
    int mipWidth = m_width >> mipLevel;
    int mipHeight = m_height >> mipLevel;
    if (mipWidth == 0) mipWidth = 1;
    if (mipHeight == 0) mipHeight = 1;

    size_t pixelSize = GetBytesPerPixel(m_format);
    size_t dataSize = mipWidth * mipHeight * m_depth * pixelSize;

    m_pixelData[mipLevel].resize(dataSize);
    std::memcpy(m_pixelData[mipLevel].data(), data, dataSize);

    UpdateRenderTexture();
    return true;
}

void* TextureAsset::GetPixels(int mipLevel) const {
    if (!m_readable) {
        return nullptr;
    }

    if (mipLevel < 0 || mipLevel >= static_cast<int>(m_pixelData.size())) {
        return nullptr;
    }

    return m_pixelData[mipLevel].data();
}

void TextureAsset::Apply(bool updateMipmaps, bool makeNoLongerReadable) {
    if (updateMipmaps && m_importSettings.generateMipmaps) {
        // TODO: Generate mipmaps
    }

    if (makeNoLongerReadable) {
        m_readable = false;
        m_pixelData.clear();
    }

    UpdateRenderTexture();
}

void TextureAsset::CreateRenderTexture() {
    auto* renderAPI = Application::Get().GetRenderAPI();
    if (!renderAPI) {
        return;
    }

    Renderer::TextureDesc desc;
    desc.type = Renderer::TextureType::Texture2D;
    desc.format = m_format;
    desc.width = static_cast<uint32_t>(m_width);
    desc.height = static_cast<uint32_t>(m_height);
    desc.depth = static_cast<uint32_t>(m_depth);
    desc.mipLevels = m_importSettings.generateMipmaps ? 0 : 1; // 0 = auto
    desc.arrayLayers = 1;
    desc.usage = Renderer::TextureUsage::Sampled;
    desc.generateMips = m_importSettings.generateMipmaps;

    m_renderTexture = renderAPI->CreateTexture(desc);

    // Upload initial data if available
    if (!m_pixelData.empty() && !m_pixelData[0].empty()) {
        m_renderTexture->UpdateData(m_pixelData[0].data(), 0, 0);
    }
}

void TextureAsset::UpdateRenderTexture() {
    if (!m_renderTexture) {
        CreateRenderTexture();
        return;
    }

    // Update texture data
    if (!m_pixelData.empty() && !m_pixelData[0].empty()) {
        m_renderTexture->UpdateData(m_pixelData[0].data(), 0, 0);
    }

    // Generate mipmaps if needed
    if (m_importSettings.generateMipmaps) {
        m_renderTexture->GenerateMipmaps();
    }
}

} // namespace Asset
} // namespace Engine
