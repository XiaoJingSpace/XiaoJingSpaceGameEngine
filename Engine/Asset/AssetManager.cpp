#include "AssetManager.h"
#include "TextureImporter.h"
#include "ModelImporter.h"
#include "AudioImporter.h"
#include "ShaderAsset.h"
#include "ShaderLabParser.h"
#include "Material.h"
#include "AnimationClip.h"
#include "TimelineAsset.h"
#include "PrefabAsset.h"
#include "../Platform/PlatformManager.h"
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <fstream>

namespace Engine {
namespace Asset {

AssetManager& AssetManager::GetInstance() {
    static AssetManager instance;
    return instance;
}

void AssetManager::RegisterAsset(std::shared_ptr<Asset> asset) {
    if (!asset) return;

    m_assetsByGUID[asset->GetGUID()] = asset;
    if (!asset->GetPath().empty()) {
        m_assetsByPath[asset->GetPath()] = asset->GetGUID();
    }
}

void AssetManager::UnregisterAsset(const Utils::GUID& guid) {
    auto it = m_assetsByGUID.find(guid);
    if (it != m_assetsByGUID.end()) {
        auto asset = it->second;
        if (!asset->GetPath().empty()) {
            m_assetsByPath.erase(asset->GetPath());
        }
        m_assetsByGUID.erase(it);
    }
}

std::shared_ptr<Asset> AssetManager::FindAsset(const Utils::GUID& guid) const {
    auto it = m_assetsByGUID.find(guid);
    if (it != m_assetsByGUID.end()) {
        return it->second;
    }
    return nullptr;
}

std::shared_ptr<Asset> AssetManager::FindAssetByPath(const std::string& path) const {
    auto it = m_assetsByPath.find(path);
    if (it != m_assetsByPath.end()) {
        return FindAsset(it->second);
    }
    return nullptr;
}

void AssetManager::Clear() {
    m_assetsByGUID.clear();
    m_assetsByPath.clear();
}

std::string AssetManager::DetectAssetType(const std::string& path) const {
    namespace fs = std::filesystem;
    fs::path filePath(path);
    std::string ext = filePath.extension().string();
    
    // Convert to lowercase
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    
    // Texture formats
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || 
        ext == ".tga" || ext == ".hdr" || ext == ".exr" || ext == ".dds" || ext == ".ktx") {
        return "Texture";
    }
    
    // Mesh formats
    if (ext == ".obj" || ext == ".fbx" || ext == ".gltf" || ext == ".glb" || ext == ".dae") {
        return "Mesh";
    }
    
    // Audio formats
    if (ext == ".wav" || ext == ".ogg" || ext == ".mp3" || ext == ".aiff" || ext == ".aif") {
        return "AudioClip";
    }
    
    // Shader
    if (ext == ".shader") {
        return "Shader";
    }
    
    // Material
    if (ext == ".mat" || ext == ".material") {
        return "Material";
    }
    
    // Animation
    if (ext == ".anim") {
        return "AnimationClip";
    }
    
    // Timeline
    if (ext == ".timeline") {
        return "TimelineAsset";
    }
    
    // Prefab
    if (ext == ".prefab") {
        return "Prefab";
    }
    
    return "Unknown";
}

std::shared_ptr<Asset> AssetManager::LoadTextureAsset(const std::string& path) {
    TextureImporter::ImportResult result = TextureImporter::ImportFromFile(path);
    if (result.success && result.texture) {
        auto texture = std::shared_ptr<TextureAsset>(result.texture.release());
        texture->SetPath(path);
        texture->SetGUID(Utils::GUID::Generate());
        RegisterAsset(texture);
        return texture;
    } else {
        Core::Log::ErrorFmt("AssetManager::LoadTextureAsset: Failed to load texture '%s': %s", 
                           path.c_str(), result.errorMessage.c_str());
        return nullptr;
    }
}

std::shared_ptr<Asset> AssetManager::LoadMeshAsset(const std::string& path) {
    ModelImporter::ImportResult result = ModelImporter::ImportFromFile(path);
    if (result.success && result.mesh) {
        auto mesh = std::shared_ptr<MeshAsset>(result.mesh.release());
        mesh->SetPath(path);
        mesh->SetGUID(Utils::GUID::Generate());
        RegisterAsset(mesh);
        return mesh;
    } else {
        Core::Log::ErrorFmt("AssetManager::LoadMeshAsset: Failed to load mesh '%s': %s", 
                           path.c_str(), result.errorMessage.c_str());
        return nullptr;
    }
}

std::shared_ptr<Asset> AssetManager::LoadAudioAsset(const std::string& path) {
    AudioImporter::ImportResult result = AudioImporter::ImportFromFile(path);
    if (result.success && result.audioClip) {
        auto audioClip = std::shared_ptr<AudioClip>(result.audioClip.release());
        audioClip->SetPath(path);
        audioClip->SetGUID(Utils::GUID::Generate());
        RegisterAsset(audioClip);
        return audioClip;
    } else {
        Core::Log::ErrorFmt("AssetManager::LoadAudioAsset: Failed to load audio '%s': %s", 
                           path.c_str(), result.errorMessage.c_str());
        return nullptr;
    }
}

std::shared_ptr<Asset> AssetManager::LoadShaderAsset(const std::string& path) {
    namespace fs = std::filesystem;
    
    // Check if file exists
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(path)) {
        Core::Log::ErrorFmt("AssetManager::LoadShaderAsset: File not found: %s", path.c_str());
        return nullptr;
    }
    
    // Read shader file
    std::ifstream file(path);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("AssetManager::LoadShaderAsset: Failed to open file: %s", path.c_str());
        return nullptr;
    }
    
    std::string shaderSource((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    // Create shader asset
    auto shader = std::make_shared<ShaderAsset>();
    shader->SetPath(path);
    shader->SetGUID(Utils::GUID::Generate());
    
    // Compile shader
    if (!shader->Compile(shaderSource)) {
        Core::Log::ErrorFmt("AssetManager::LoadShaderAsset: Failed to compile shader '%s'", path.c_str());
        return nullptr;
    }
    
    RegisterAsset(shader);
    return shader;
}

std::shared_ptr<Asset> AssetManager::LoadMaterialAsset(const std::string& path) {
    namespace fs = std::filesystem;
    
    // Check if file exists
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(path)) {
        Core::Log::ErrorFmt("AssetManager::LoadMaterialAsset: File not found: %s", path.c_str());
        return nullptr;
    }
    
    // Read material file (JSON format)
    std::ifstream file(path);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("AssetManager::LoadMaterialAsset: Failed to open file: %s", path.c_str());
        return nullptr;
    }
    
    std::string jsonContent((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    // Create material asset
    auto material = std::make_shared<Material>();
    material->SetPath(path);
    material->SetGUID(Utils::GUID::Generate());
    
    // Parse JSON and load material properties
    // Note: In a full implementation, would use JSONSerializer to deserialize
    // For now, create empty material (can be extended later)
    
    RegisterAsset(material);
    return material;
}

std::shared_ptr<Asset> AssetManager::LoadAnimationClipAsset(const std::string& path) {
    namespace fs = std::filesystem;
    
    // Check if file exists
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(path)) {
        Core::Log::ErrorFmt("AssetManager::LoadAnimationClipAsset: File not found: %s", path.c_str());
        return nullptr;
    }
    
    // Create animation clip asset
    auto clip = std::make_shared<AnimationClip>();
    clip->SetPath(path);
    clip->SetGUID(Utils::GUID::Generate());
    
    // Load from file (AnimationClip has LoadFromFile method)
    if (!clip->LoadFromFile(path)) {
        Core::Log::ErrorFmt("AssetManager::LoadAnimationClipAsset: Failed to load animation clip '%s'", path.c_str());
        return nullptr;
    }
    
    RegisterAsset(clip);
    return clip;
}

std::shared_ptr<Asset> AssetManager::LoadTimelineAsset(const std::string& path) {
    namespace fs = std::filesystem;
    
    // Check if file exists
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(path)) {
        Core::Log::ErrorFmt("AssetManager::LoadTimelineAsset: File not found: %s", path.c_str());
        return nullptr;
    }
    
    // Create timeline asset
    auto timeline = std::make_shared<TimelineAsset>();
    timeline->SetPath(path);
    timeline->SetGUID(Utils::GUID::Generate());
    
    // Load from file (TimelineAsset has LoadFromFile method)
    if (!timeline->LoadFromFile(path)) {
        Core::Log::ErrorFmt("AssetManager::LoadTimelineAsset: Failed to load timeline '%s'", path.c_str());
        return nullptr;
    }
    
    RegisterAsset(timeline);
    return timeline;
}

std::shared_ptr<Asset> AssetManager::LoadPrefabAsset(const std::string& path) {
    namespace fs = std::filesystem;
    
    // Check if file exists
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(path)) {
        Core::Log::ErrorFmt("AssetManager::LoadPrefabAsset: File not found: %s", path.c_str());
        return nullptr;
    }
    
    // Create prefab asset
    auto prefab = std::make_shared<PrefabAsset>();
    prefab->SetPath(path);
    prefab->SetGUID(Utils::GUID::Generate());
    
    // Load from file (PrefabAsset has LoadFromFile method)
    if (!prefab->LoadFromFile(path)) {
        Core::Log::ErrorFmt("AssetManager::LoadPrefabAsset: Failed to load prefab '%s'", path.c_str());
        return nullptr;
    }
    
    RegisterAsset(prefab);
    return prefab;
}

} // namespace Asset
} // namespace Engine
