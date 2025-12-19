#include "IconManager.h"
#include "../../Asset/TextureManager.h"
#include "../../Core/Log.h"
#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

IconManager& IconManager::GetInstance() {
    static IconManager instance;
    return instance;
}

void IconManager::Initialize(const std::string& iconDirectory) {
    if (m_initialized) {
        return;
    }

    m_iconDirectory = iconDirectory;
    
    // Create default icons
    CreateDefaultIcons();
    
    // Register default extension mappings
    RegisterExtensionIcon(".png", "texture");
    RegisterExtensionIcon(".jpg", "texture");
    RegisterExtensionIcon(".jpeg", "texture");
    RegisterExtensionIcon(".tga", "texture");
    RegisterExtensionIcon(".bmp", "texture");
    RegisterExtensionIcon(".dds", "texture");
    RegisterExtensionIcon(".ktx", "texture");
    
    RegisterExtensionIcon(".shader", "shader");
    RegisterExtensionIcon(".glsl", "shader");
    RegisterExtensionIcon(".hlsl", "shader");
    
    RegisterExtensionIcon(".mat", "material");
    RegisterExtensionIcon(".material", "material");
    
    RegisterExtensionIcon(".prefab", "prefab");
    
    RegisterExtensionIcon(".cs", "script");
    RegisterExtensionIcon(".cpp", "script");
    RegisterExtensionIcon(".h", "script");
    RegisterExtensionIcon(".hpp", "script");
    
    RegisterExtensionIcon(".fbx", "mesh");
    RegisterExtensionIcon(".obj", "mesh");
    RegisterExtensionIcon(".dae", "mesh");
    RegisterExtensionIcon(".gltf", "mesh");
    RegisterExtensionIcon(".glb", "mesh");
    
    RegisterExtensionIcon(".wav", "audio");
    RegisterExtensionIcon(".mp3", "audio");
    RegisterExtensionIcon(".ogg", "audio");
    
    RegisterExtensionIcon(".asset", "asset");
    RegisterExtensionIcon(".anim", "animation");
    RegisterExtensionIcon(".timeline", "timeline");
    
    // Register default asset type mappings
    RegisterAssetTypeIcon("Texture", "texture");
    RegisterAssetTypeIcon("Shader", "shader");
    RegisterAssetTypeIcon("Material", "material");
    RegisterAssetTypeIcon("Prefab", "prefab");
    RegisterAssetTypeIcon("Mesh", "mesh");
    RegisterAssetTypeIcon("Audio", "audio");
    RegisterAssetTypeIcon("Animation", "animation");
    RegisterAssetTypeIcon("Timeline", "timeline");
    
    // Load icons from directory if provided
    if (!m_iconDirectory.empty() && fs::exists(m_iconDirectory)) {
        try {
            for (const auto& entry : fs::directory_iterator(m_iconDirectory)) {
                if (entry.is_regular_file()) {
                    std::string ext = entry.path().extension().string();
                    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                    
                    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga") {
                        std::string iconName = entry.path().stem().string();
                        LoadIcon(entry.path().string(), iconName);
                    }
                }
            }
        } catch (const std::exception& e) {
            Core::Log::WarningFmt("Failed to load icons from directory: %s", e.what());
        }
    }
    
    m_initialized = true;
    Core::Log::Info("IconManager initialized");
}

void IconManager::Shutdown() {
    m_icons.clear();
    m_extensionToIcon.clear();
    m_assetTypeToIcon.clear();
    m_initialized = false;
}

bool IconManager::LoadIcon(const std::string& iconPath, const std::string& iconName) {
    auto& textureManager = Asset::TextureManager::GetInstance();
    auto texture = textureManager.LoadTexture(iconPath);
    
    if (!texture) {
        Core::Log::WarningFmt("Failed to load icon: %s", iconPath.c_str());
        return false;
    }
    
    std::string name = iconName.empty() ? fs::path(iconPath).stem().string() : iconName;
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    
    m_icons[name] = std::move(texture);
    return true;
}

Asset::TextureAsset* IconManager::GetIcon(const std::string& iconName) const {
    std::string name = iconName;
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    
    auto it = m_icons.find(name);
    if (it != m_icons.end()) {
        return it->second.get();
    }
    
    return nullptr;
}

Asset::TextureAsset* IconManager::GetIconForExtension(const std::string& extension) const {
    std::string ext = extension;
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    auto it = m_extensionToIcon.find(ext);
    if (it != m_extensionToIcon.end()) {
        return GetIcon(it->second);
    }
    
    return GetIcon("file");  // Default file icon
}

Asset::TextureAsset* IconManager::GetIconForAssetType(const std::string& assetType) const {
    std::string type = assetType;
    std::transform(type.begin(), type.end(), type.begin(), ::tolower);
    
    auto it = m_assetTypeToIcon.find(type);
    if (it != m_assetTypeToIcon.end()) {
        return GetIcon(it->second);
    }
    
    return GetIcon("asset");  // Default asset icon
}

void IconManager::RegisterExtensionIcon(const std::string& extension, const std::string& iconName) {
    std::string ext = extension;
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    std::string name = iconName;
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    
    m_extensionToIcon[ext] = name;
}

void IconManager::RegisterAssetTypeIcon(const std::string& assetType, const std::string& iconName) {
    std::string type = assetType;
    std::transform(type.begin(), type.end(), type.begin(), ::tolower);
    
    std::string name = iconName;
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    
    m_assetTypeToIcon[type] = name;
}

void* IconManager::GetImGuiTextureID(const std::string& iconName) const {
    auto* icon = GetIcon(iconName);
    if (!icon) {
        return nullptr;
    }
    
    auto* renderTexture = icon->GetRenderTexture();
    if (!renderTexture) {
        icon->Apply();
        renderTexture = icon->GetRenderTexture();
    }
    
    if (!renderTexture) {
        return nullptr;
    }
    
    return renderTexture->GetNativeHandle();
}

void* IconManager::GetImGuiTextureIDForExtension(const std::string& extension) const {
    auto* icon = GetIconForExtension(extension);
    if (!icon) {
        return nullptr;
    }
    
    return GetImGuiTextureID(extension);
}

void IconManager::CreateDefaultIcons() {
    // Create simple colored square icons as placeholders
    // In a real implementation, these would be loaded from actual icon files
    
    // Create a simple 16x16 colored texture for each default icon type
    auto createColoredIcon = [](const std::string& name, uint8_t r, uint8_t g, uint8_t b) {
        auto texture = std::make_unique<Asset::TextureAsset>();
        
        const int size = 16;
        std::vector<uint8_t> pixels(size * size * 4);
        for (int i = 0; i < size * size; ++i) {
            pixels[i * 4 + 0] = r;
            pixels[i * 4 + 1] = g;
            pixels[i * 4 + 2] = b;
            pixels[i * 4 + 3] = 255;
        }
        
        if (texture->Initialize(size, size, 1, Renderer::TextureFormat::RGBA8_UNORM, pixels.data())) {
            texture->Apply();
            return texture;
        }
        
        return std::unique_ptr<Asset::TextureAsset>();
    };
    
    // Create default icons with distinct colors
    auto fileIcon = createColoredIcon("file", 200, 200, 200);      // Gray
    auto textureIcon = createColoredIcon("texture", 100, 150, 255); // Blue
    auto shaderIcon = createColoredIcon("shader", 255, 200, 100);   // Orange
    auto materialIcon = createColoredIcon("material", 255, 100, 150); // Pink
    auto prefabIcon = createColoredIcon("prefab", 255, 200, 50);    // Yellow
    auto scriptIcon = createColoredIcon("script", 100, 255, 100);   // Green
    auto meshIcon = createColoredIcon("mesh", 200, 100, 255);       // Purple
    auto audioIcon = createColoredIcon("audio", 255, 150, 100);     // Orange-red
    auto assetIcon = createColoredIcon("asset", 150, 150, 200);     // Light purple
    auto animationIcon = createColoredIcon("animation", 100, 255, 200); // Cyan
    auto timelineIcon = createColoredIcon("timeline", 255, 100, 200);  // Magenta
    
    if (fileIcon) m_icons["file"] = std::move(fileIcon);
    if (textureIcon) m_icons["texture"] = std::move(textureIcon);
    if (shaderIcon) m_icons["shader"] = std::move(shaderIcon);
    if (materialIcon) m_icons["material"] = std::move(materialIcon);
    if (prefabIcon) m_icons["prefab"] = std::move(prefabIcon);
    if (scriptIcon) m_icons["script"] = std::move(scriptIcon);
    if (meshIcon) m_icons["mesh"] = std::move(meshIcon);
    if (audioIcon) m_icons["audio"] = std::move(audioIcon);
    if (assetIcon) m_icons["asset"] = std::move(assetIcon);
    if (animationIcon) m_icons["animation"] = std::move(animationIcon);
    if (timelineIcon) m_icons["timeline"] = std::move(timelineIcon);
}

} // namespace UI
} // namespace Engine
