#pragma once

#include "../../Asset/TextureAsset.h"
#include <string>
#include <unordered_map>
#include <memory>

namespace Engine {
namespace UI {

/**
 * @brief Icon manager for editor UI
 * 
 * Manages icon resources for different asset types and file extensions.
 * Supports loading icons from files and caching them for efficient reuse.
 */
class IconManager {
public:
    /**
     * @brief Get singleton instance
     */
    static IconManager& GetInstance();

    /**
     * @brief Initialize icon manager
     * @param iconDirectory Directory containing icon files
     */
    void Initialize(const std::string& iconDirectory = "");

    /**
     * @brief Shutdown icon manager
     */
    void Shutdown();

    /**
     * @brief Load icon from file
     * @param iconPath Path to icon file
     * @param iconName Name to register icon under (optional, uses filename if empty)
     * @return true if loaded successfully
     */
    bool LoadIcon(const std::string& iconPath, const std::string& iconName = "");

    /**
     * @brief Get icon by name
     * @param iconName Icon name
     * @return TextureAsset pointer, or nullptr if not found
     */
    Asset::TextureAsset* GetIcon(const std::string& iconName) const;

    /**
     * @brief Get icon for file extension
     * @param extension File extension (e.g., ".png", ".shader")
     * @return TextureAsset pointer, or nullptr if not found
     */
    Asset::TextureAsset* GetIconForExtension(const std::string& extension) const;

    /**
     * @brief Get icon for asset type
     * @param assetType Asset type name (e.g., "Texture", "Shader", "Material")
     * @return TextureAsset pointer, or nullptr if not found
     */
    Asset::TextureAsset* GetIconForAssetType(const std::string& assetType) const;

    /**
     * @brief Register icon mapping for extension
     * @param extension File extension
     * @param iconName Icon name
     */
    void RegisterExtensionIcon(const std::string& extension, const std::string& iconName);

    /**
     * @brief Register icon mapping for asset type
     * @param assetType Asset type name
     * @param iconName Icon name
     */
    void RegisterAssetTypeIcon(const std::string& assetType, const std::string& iconName);

    /**
     * @brief Get ImGui texture ID for icon
     * @param iconName Icon name
     * @return ImTextureID, or nullptr if not found
     */
    void* GetImGuiTextureID(const std::string& iconName) const;

    /**
     * @brief Get ImGui texture ID for extension
     * @param extension File extension
     * @return ImTextureID, or nullptr if not found
     */
    void* GetImGuiTextureIDForExtension(const std::string& extension) const;

    /**
     * @brief Create default icons (colored squares as placeholders)
     */
    void CreateDefaultIcons();

private:
    IconManager() = default;
    ~IconManager() = default;
    IconManager(const IconManager&) = delete;
    IconManager& operator=(const IconManager&) = delete;

    std::string m_iconDirectory;
    std::unordered_map<std::string, std::unique_ptr<Asset::TextureAsset>> m_icons;
    std::unordered_map<std::string, std::string> m_extensionToIcon;
    std::unordered_map<std::string, std::string> m_assetTypeToIcon;
    
    bool m_initialized = false;
};

} // namespace UI
} // namespace Engine
