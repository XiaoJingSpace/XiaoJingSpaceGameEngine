#pragma once

#include "../Renderer/RenderAPI.h"
#include <cstdint>

namespace Engine {
namespace Asset {

/**
 * @brief Unity-style texture filter mode
 */
enum class TextureFilterMode {
    Point,      // Nearest neighbor filtering
    Bilinear,   // Linear filtering
    Trilinear   // Linear filtering with mipmaps
};

/**
 * @brief Unity-style texture wrap mode
 */
enum class TextureWrapMode {
    Repeat,
    Clamp,
    Mirror,
    MirrorOnce
};

/**
 * @brief Compression quality for texture compression
 */
enum class CompressionQuality {
    None,
    Low,
    Normal,
    High
};

/**
 * @brief Convert TextureFilterMode to Renderer::FilterMode
 */
inline Renderer::FilterMode ToFilterMode(TextureFilterMode mode) {
    switch (mode) {
        case TextureFilterMode::Point:
            return Renderer::FilterMode::Nearest;
        case TextureFilterMode::Bilinear:
        case TextureFilterMode::Trilinear:
            return Renderer::FilterMode::Linear;
        default:
            return Renderer::FilterMode::Linear;
    }
}

/**
 * @brief Convert TextureWrapMode to Renderer::WrapMode
 */
inline Renderer::WrapMode ToWrapMode(TextureWrapMode mode) {
    switch (mode) {
        case TextureWrapMode::Repeat:
            return Renderer::WrapMode::Repeat;
        case TextureWrapMode::Clamp:
            return Renderer::WrapMode::ClampToEdge;
        case TextureWrapMode::Mirror:
        case TextureWrapMode::MirrorOnce:
            return Renderer::WrapMode::MirroredRepeat;
        default:
            return Renderer::WrapMode::Repeat;
    }
}

} // namespace Asset
} // namespace Engine
