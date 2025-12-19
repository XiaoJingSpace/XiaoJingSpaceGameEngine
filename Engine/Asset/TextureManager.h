#pragma once

#include "TextureAsset.h"
#include "../Core/Utils/GUID.h"
#include <string>
#include <memory>
#include <unordered_map>

namespace Engine {
namespace Asset {

/**
 * @brief Texture manager for caching and managing textures
 * 
 * Provides:
 * - Texture caching
 * - Reference counting
 * - Async loading support
 */
class TextureManager {
public:
    static TextureManager& GetInstance();

    // Load texture (with caching)
    std::shared_ptr<TextureAsset> LoadTexture(const std::string& path,
                                               const TextureAsset::ImportSettings& settings = TextureAsset::ImportSettings());

    // Get texture by GUID
    std::shared_ptr<TextureAsset> GetTexture(const Utils::GUID& guid) const;

    // Get texture by path
    std::shared_ptr<TextureAsset> GetTextureByPath(const std::string& path) const;

    // Unload texture
    void UnloadTexture(const Utils::GUID& guid);

    // Clear all textures
    void Clear();

private:
    TextureManager() = default;
    ~TextureManager() = default;
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    std::unordered_map<Utils::GUID, std::shared_ptr<TextureAsset>> m_textures;
    std::unordered_map<std::string, Utils::GUID> m_texturesByPath;
};

} // namespace Asset
} // namespace Engine
