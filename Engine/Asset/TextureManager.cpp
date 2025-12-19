#include "TextureManager.h"
#include "TextureImporter.h"
#include "AssetManager.h"

namespace Engine {
namespace Asset {

TextureManager& TextureManager::GetInstance() {
    static TextureManager instance;
    return instance;
}

std::shared_ptr<TextureAsset> TextureManager::LoadTexture(
    const std::string& path,
    const TextureAsset::ImportSettings& settings) {
    
    // Check cache
    auto it = m_texturesByPath.find(path);
    if (it != m_texturesByPath.end()) {
        auto texture = GetTexture(it->second);
        if (texture) {
            return texture;
        }
    }

    // Import texture
    auto result = TextureImporter::ImportFromFile(path, settings);
    if (!result.success) {
        return nullptr;
    }

    auto texture = std::shared_ptr<TextureAsset>(result.texture.release());
    
    // Register with asset manager
    AssetManager::GetInstance().RegisterAsset(texture);

    // Cache texture
    m_textures[texture->GetGUID()] = texture;
    m_texturesByPath[path] = texture->GetGUID();

    return texture;
}

std::shared_ptr<TextureAsset> TextureManager::GetTexture(const Utils::GUID& guid) const {
    auto it = m_textures.find(guid);
    if (it != m_textures.end()) {
        return it->second;
    }
    return nullptr;
}

std::shared_ptr<TextureAsset> TextureManager::GetTextureByPath(const std::string& path) const {
    auto it = m_texturesByPath.find(path);
    if (it != m_texturesByPath.end()) {
        return GetTexture(it->second);
    }
    return nullptr;
}

void TextureManager::UnloadTexture(const Utils::GUID& guid) {
    auto it = m_textures.find(guid);
    if (it != m_textures.end()) {
        auto texture = it->second;
        if (!texture->GetPath().empty()) {
            m_texturesByPath.erase(texture->GetPath());
        }
        m_textures.erase(it);
        AssetManager::GetInstance().UnregisterAsset(guid);
    }
}

void TextureManager::Clear() {
    m_textures.clear();
    m_texturesByPath.clear();
}

} // namespace Asset
} // namespace Engine
