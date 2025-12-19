#include "AssetDatabase.h"
#include "AssetManager.h"
#include "../Core/Utils/GUID.h"
#include "../Core/Log.h"
#include "../Core/Serialization/JSONDeserializer.h"
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <regex>
#include <sstream>

namespace fs = std::filesystem;

namespace Engine {
namespace Asset {

AssetDatabase& AssetDatabase::GetInstance() {
    static AssetDatabase instance;
    return instance;
}

void AssetDatabase::Initialize(const std::string& assetsPath) {
    assetsPath_ = assetsPath;
    Refresh();
}

void AssetDatabase::Refresh() {
    // Don't clear existing mappings - update incrementally
    // This allows Refresh to be called without losing loaded asset references
    
    if (!assetsPath_.empty() && fs::exists(assetsPath_)) {
        ScanDirectory(assetsPath_);
    }
    
    // Clean up assets that no longer exist
    std::vector<std::string> pathsToRemove;
    for (const auto& pair : pathToGUID_) {
        if (!fs::exists(pair.first)) {
            pathsToRemove.push_back(pair.first);
        }
    }
    
    for (const auto& path : pathsToRemove) {
        UnregisterAsset(path);
    }
}

Utils::GUID AssetDatabase::GetGUIDFromPath(const std::string& path) const {
    auto it = pathToGUID_.find(path);
    if (it != pathToGUID_.end()) {
        return it->second;
    }
    return Utils::GUID::Invalid();
}

std::string AssetDatabase::GetPathFromGUID(const Utils::GUID& guid) const {
    auto it = guidToPath_.find(guid);
    if (it != guidToPath_.end()) {
        return it->second;
    }
    return "";
}

void AssetDatabase::RegisterAsset(const std::string& path, const Utils::GUID& guid, const std::string& type) {
    pathToGUID_[path] = guid;
    guidToPath_[guid] = path;
    guidToType_[guid] = type;
}

void AssetDatabase::UnregisterAsset(const std::string& path) {
    auto it = pathToGUID_.find(path);
    if (it != pathToGUID_.end()) {
        Utils::GUID guid = it->second;
        pathToGUID_.erase(it);
        guidToPath_.erase(guid);
        guidToType_.erase(guid);
        dependencies_.erase(guid);
    }
}

std::vector<std::string> AssetDatabase::FindAssetsByType(const std::string& type) const {
    std::vector<std::string> result;
    
    for (const auto& pair : guidToType_) {
        if (pair.second == type) {
            auto pathIt = guidToPath_.find(pair.first);
            if (pathIt != guidToPath_.end()) {
                result.push_back(pathIt->second);
            }
        }
    }
    
    return result;
}

std::vector<Utils::GUID> AssetDatabase::GetDependencies(const Utils::GUID& guid) const {
    auto it = dependencies_.find(guid);
    if (it != dependencies_.end()) {
        return it->second;
    }
    return {};
}

void AssetDatabase::AddDependency(const Utils::GUID& asset, const Utils::GUID& dependency) {
    dependencies_[asset].push_back(dependency);
}

std::vector<std::string> AssetDatabase::GetAllAssets() const {
    std::vector<std::string> result;
    result.reserve(pathToGUID_.size());
    
    for (const auto& pair : pathToGUID_) {
        result.push_back(pair.first);
    }
    
    return result;
}

void AssetDatabase::ScanDirectory(const std::string& directory) {
    try {
        for (const auto& entry : fs::recursive_directory_iterator(directory)) {
            if (entry.is_regular_file() && IsAssetFile(entry.path().string())) {
                std::string path = entry.path().string();
                
                // Skip .meta files
                if (path.find(".meta") != std::string::npos) {
                    continue;
                }
                
                // Check if already registered
                if (pathToGUID_.find(path) != pathToGUID_.end()) {
                    continue;
                }
                
                Utils::GUID guid = Utils::GUID::Invalid();
                
                // Try to load GUID from .meta file
                std::string metaPath = path + ".meta";
                if (fs::exists(metaPath)) {
                    std::ifstream metaFile(metaPath);
                    if (metaFile.is_open()) {
                        std::string metaContent((std::istreambuf_iterator<char>(metaFile)), 
                                               std::istreambuf_iterator<char>());
                        metaFile.close();
                        
                        // Parse GUID from meta file
                        try {
                            Serialization::JSONDeserializer deserializer(metaContent);
                            if (deserializer.BeginObject("AssetMeta")) {
                                std::string guidStr;
                                if (deserializer.ReadString("guid", guidStr)) {
                                    guid = Utils::GUID::FromString(guidStr);
                                }
                                deserializer.EndObject();
                            }
                        } catch (...) {
                            // Failed to parse meta file, generate new GUID
                        }
                    }
                }
                
                // Generate new GUID if not found in meta file
                if (!guid.IsValid()) {
                    guid = Utils::GUID::Generate();
                    
                    // Save GUID to .meta file
                    std::ofstream metaFile(metaPath);
                    if (metaFile.is_open()) {
                        metaFile << "{\n";
                        metaFile << "  \"guid\": \"" << guid.ToString() << "\"\n";
                        metaFile << "}\n";
                        metaFile.close();
                    }
                }
                
                // Determine asset type from extension
                std::string ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                std::string type = "Unknown";
                if (ext == ".prefab") {
                    type = "Prefab";
                } else if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".dds" || ext == ".ktx") {
                    type = "Texture";
                } else if (ext == ".shader") {
                    type = "Shader";
                } else if (ext == ".mat" || ext == ".material") {
                    type = "Material";
                } else if (ext == ".anim") {
                    type = "AnimationClip";
                } else if (ext == ".timeline") {
                    type = "TimelineAsset";
                } else if (ext == ".obj" || ext == ".fbx" || ext == ".gltf" || ext == ".glb" || ext == ".dae") {
                    type = "Mesh";
                } else if (ext == ".wav" || ext == ".mp3" || ext == ".ogg" || ext == ".aiff") {
                    type = "AudioClip";
                }
                
                RegisterAsset(path, guid, type);
            }
        }
    } catch (const std::exception& e) {
        Core::Log::WarningFmt("Error scanning directory: %s", e.what());
    }
}

bool AssetDatabase::IsAssetFile(const std::string& path) const {
    std::string ext = fs::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    // List of asset file extensions
    static const std::vector<std::string> assetExtensions = {
        ".prefab", ".png", ".jpg", ".jpeg", ".tga", ".dds", ".ktx",
        ".shader", ".mat", ".material", ".anim", ".timeline",
        ".fbx", ".obj", ".dae", ".gltf", ".glb", ".wav", ".mp3", ".ogg", ".aiff"
    };
    
    return std::find(assetExtensions.begin(), assetExtensions.end(), ext) != assetExtensions.end();
}

bool AssetDatabase::ImportAsset(const std::string& path) {
    if (!fs::exists(path)) {
        Core::Log::ErrorFmt("Asset file not found: %s", path.c_str());
        return false;
    }
    
    // Check if already registered
    if (pathToGUID_.find(path) != pathToGUID_.end()) {
        return true; // Already imported
    }
    
    // Register asset
    Utils::GUID guid = Utils::GUID::Generate();
    std::string ext = fs::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    std::string type = "Unknown";
    if (ext == ".prefab") type = "Prefab";
    else if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".dds" || ext == ".ktx") type = "Texture";
    else if (ext == ".shader") type = "Shader";
    else if (ext == ".mat" || ext == ".material") type = "Material";
    else if (ext == ".anim") type = "AnimationClip";
    else if (ext == ".timeline") type = "TimelineAsset";
    else if (ext == ".obj" || ext == ".fbx" || ext == ".gltf" || ext == ".glb" || ext == ".dae") type = "Mesh";
    else if (ext == ".wav" || ext == ".mp3" || ext == ".ogg" || ext == ".aiff") type = "AudioClip";
    
    RegisterAsset(path, guid, type);
    
    // Load asset via AssetManager
    AssetManager::GetInstance().LoadAsset(path);
    
    Core::Log::InfoFmt("Imported asset: %s", path.c_str());
    return true;
}

bool AssetDatabase::ReimportAsset(const std::string& path) {
    // Unload asset
    AssetManager::GetInstance().UnloadAsset(path);
    
    // Reload asset
    return AssetManager::GetInstance().LoadAsset(path);
}

bool AssetDatabase::MoveAsset(const std::string& oldPath, const std::string& newPath) {
    if (!fs::exists(oldPath)) {
        Core::Log::ErrorFmt("Source asset not found: %s", oldPath.c_str());
        return false;
    }
    
    if (fs::exists(newPath)) {
        Core::Log::ErrorFmt("Destination asset already exists: %s", newPath.c_str());
        return false;
    }
    
    // Get GUID from old path
    Utils::GUID guid = GetGUIDFromPath(oldPath);
    if (!guid.IsValid()) {
        guid = Utils::GUID::Generate();
    }
    
    // Move file
    try {
        fs::rename(oldPath, newPath);
        
        // Move meta file if exists
        std::string oldMetaPath = oldPath + ".meta";
        std::string newMetaPath = newPath + ".meta";
        if (fs::exists(oldMetaPath)) {
            fs::rename(oldMetaPath, newMetaPath);
        }
        
        // Update registration
        UnregisterAsset(oldPath);
        std::string type = guidToType_[guid];
        RegisterAsset(newPath, guid, type);
        
        Core::Log::InfoFmt("Moved asset: %s -> %s", oldPath.c_str(), newPath.c_str());
        return true;
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("Failed to move asset: %s", e.what());
        return false;
    }
}

bool AssetDatabase::DeleteAsset(const std::string& path) {
    if (!fs::exists(path)) {
        Core::Log::WarningFmt("Asset file not found: %s", path.c_str());
        return false;
    }
    
    // Unload asset
    AssetManager::GetInstance().UnloadAsset(path);
    
    // Delete file
    try {
        fs::remove(path);
        
        // Delete meta file if exists
        std::string metaPath = path + ".meta";
        if (fs::exists(metaPath)) {
            fs::remove(metaPath);
        }
        
        // Unregister
        UnregisterAsset(path);
        
        Core::Log::InfoFmt("Deleted asset: %s", path.c_str());
        return true;
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("Failed to delete asset: %s", e.what());
        return false;
    }
}

bool AssetDatabase::CreateAsset(const std::string& path, const std::string& type) {
    if (fs::exists(path)) {
        Core::Log::ErrorFmt("Asset already exists: %s", path.c_str());
        return false;
    }
    
    // Create directory if needed
    fs::path dirPath = fs::path(path).parent_path();
    if (!dirPath.empty() && !fs::exists(dirPath)) {
        fs::create_directories(dirPath);
    }
    
    // Create empty asset file
    std::ofstream file(path);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("Failed to create asset file: %s", path.c_str());
        return false;
    }
    
    // Write basic asset content based on type
    if (type == "Material") {
        file << "{\n";
        file << "  \"type\": \"Material\",\n";
        file << "  \"shader\": \"\",\n";
        file << "  \"properties\": {}\n";
        file << "}\n";
    } else if (type == "Prefab") {
        file << "{\n";
        file << "  \"type\": \"Prefab\",\n";
        file << "  \"gameObjects\": []\n";
        file << "}\n";
    }
    
    file.close();
    
    // Register asset
    Utils::GUID guid = Utils::GUID::Generate();
    RegisterAsset(path, guid, type);
    
    // Create meta file
    std::string metaPath = path + ".meta";
    std::ofstream metaFile(metaPath);
    if (metaFile.is_open()) {
        metaFile << "{\n";
        metaFile << "  \"guid\": \"" << guid.ToString() << "\",\n";
        metaFile << "  \"type\": \"" << type << "\"\n";
        metaFile << "}\n";
        metaFile.close();
    }
    
    Core::Log::InfoFmt("Created asset: %s", path.c_str());
    return true;
}

void AssetDatabase::SaveAssets() {
    // Save all modified assets
    AssetManager::GetInstance().SaveAllAssets();
}

std::shared_ptr<Asset> AssetDatabase::LoadAssetAtPath(const std::string& path) {
    return AssetManager::GetInstance().LoadAsset(path);
}

std::vector<std::shared_ptr<Asset>> AssetDatabase::LoadAllAssetsAtPath(const std::string& path) {
    std::vector<std::shared_ptr<Asset>> result;
    
    if (!fs::exists(path)) {
        return result;
    }
    
    if (fs::is_directory(path)) {
        // Load all assets in directory
        for (const auto& entry : fs::recursive_directory_iterator(path)) {
            if (entry.is_regular_file() && IsAssetFile(entry.path().string())) {
                auto asset = LoadAssetAtPath(entry.path().string());
                if (asset) {
                    result.push_back(asset);
                }
            }
        }
    } else {
        // Single file
        auto asset = LoadAssetAtPath(path);
        if (asset) {
            result.push_back(asset);
        }
    }
    
    return result;
}

std::vector<std::string> AssetDatabase::FindAssets(const std::string& filter, const std::string& typeFilter) const {
    std::vector<std::string> result;
    
    // Convert filter to regex pattern
    std::string pattern = filter;
    // Replace * with .*
    size_t pos = 0;
    while ((pos = pattern.find('*', pos)) != std::string::npos) {
        pattern.replace(pos, 1, ".*");
        pos += 2;
    }
    // Replace ? with .
    pos = 0;
    while ((pos = pattern.find('?', pos)) != std::string::npos) {
        pattern.replace(pos, 1, ".");
        pos += 1;
    }
    
    std::regex filterRegex(pattern, std::regex_constants::icase);
    
    for (const auto& pair : pathToGUID_) {
        const std::string& path = pair.first;
        const Utils::GUID& guid = pair.second;
        
        // Check type filter
        if (!typeFilter.empty()) {
            auto typeIt = guidToType_.find(guid);
            if (typeIt == guidToType_.end() || typeIt->second != typeFilter) {
                continue;
            }
        }
        
        // Check path filter
        std::string fileName = fs::path(path).filename().string();
        if (std::regex_search(fileName, filterRegex) || std::regex_search(path, filterRegex)) {
            result.push_back(path);
        }
    }
    
    return result;
}

} // namespace Asset
} // namespace Engine
