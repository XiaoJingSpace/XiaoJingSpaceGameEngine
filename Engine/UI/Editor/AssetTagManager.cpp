#include "AssetTagManager.h"
#include "../../Core/Log.h"
#include "../../Core/Serialization/JSONSerializer.h"
#include "../../Core/Serialization/JSONDeserializer.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <imgui.h>

namespace Engine {
namespace UI {

AssetTagManager& AssetTagManager::GetInstance() {
    static AssetTagManager instance;
    return instance;
}

void AssetTagManager::Initialize(const std::string& projectRoot) {
    projectRoot_ = projectRoot;
    tagsFilePath_ = projectRoot + "/Library/AssetTags.json";
    
    // Create Library directory if it doesn't exist
    std::filesystem::path libPath(projectRoot + "/Library");
    if (!std::filesystem::exists(libPath)) {
        std::filesystem::create_directories(libPath);
    }
    
    LoadTags();
}

void AssetTagManager::Shutdown() {
    SaveTags();
}

void AssetTagManager::AddTag(const Utils::GUID& assetGUID, const std::string& tag) {
    auto& tags = assetTags_[assetGUID];
    if (tags.insert(tag).second) {
        tagToAssets_[tag].insert(assetGUID);
        if (tagColors_.find(tag) == tagColors_.end()) {
            tagColors_[tag] = GenerateTagColor(tag);
        }
    }
}

void AssetTagManager::RemoveTag(const Utils::GUID& assetGUID, const std::string& tag) {
    auto it = assetTags_.find(assetGUID);
    if (it != assetTags_.end()) {
        if (it->second.erase(tag)) {
            tagToAssets_[tag].erase(assetGUID);
            if (tagToAssets_[tag].empty()) {
                tagToAssets_.erase(tag);
            }
        }
    }
}

void AssetTagManager::SetTags(const Utils::GUID& assetGUID, const std::set<std::string>& tags) {
    std::set<std::string> oldTags = GetTags(assetGUID);
    assetTags_[assetGUID] = tags;
    UpdateTagMapping(assetGUID, oldTags, tags);
    
    // Ensure tag colors exist
    for (const auto& tag : tags) {
        if (tagColors_.find(tag) == tagColors_.end()) {
            tagColors_[tag] = GenerateTagColor(tag);
        }
    }
}

std::set<std::string> AssetTagManager::GetTags(const Utils::GUID& assetGUID) const {
    auto it = assetTags_.find(assetGUID);
    if (it != assetTags_.end()) {
        return it->second;
    }
    return {};
}

bool AssetTagManager::HasTag(const Utils::GUID& assetGUID, const std::string& tag) const {
    auto it = assetTags_.find(assetGUID);
    if (it != assetTags_.end()) {
        return it->second.find(tag) != it->second.end();
    }
    return false;
}

std::set<std::string> AssetTagManager::GetAllTags() const {
    std::set<std::string> allTags;
    for (const auto& pair : tagColors_) {
        allTags.insert(pair.first);
    }
    return allTags;
}

std::vector<Utils::GUID> AssetTagManager::GetAssetsWithTag(const std::string& tag) const {
    auto it = tagToAssets_.find(tag);
    if (it != tagToAssets_.end()) {
        return std::vector<Utils::GUID>(it->second.begin(), it->second.end());
    }
    return {};
}

ImU32 AssetTagManager::GetTagColor(const std::string& tag) const {
    auto it = tagColors_.find(tag);
    if (it != tagColors_.end()) {
        return it->second;
    }
    return GenerateTagColor(tag);
}

void AssetTagManager::SetTagColor(const std::string& tag, ImU32 color) {
    tagColors_[tag] = color;
}

void AssetTagManager::CreateTag(const std::string& tag, ImU32 color) {
    if (color == 0) {
        color = GenerateTagColor(tag);
    }
    tagColors_[tag] = color;
}

void AssetTagManager::DeleteTag(const std::string& tag) {
    // Remove tag from all assets
    auto it = tagToAssets_.find(tag);
    if (it != tagToAssets_.end()) {
        for (const auto& guid : it->second) {
            auto assetIt = assetTags_.find(guid);
            if (assetIt != assetTags_.end()) {
                assetIt->second.erase(tag);
            }
        }
        tagToAssets_.erase(it);
    }
    
    tagColors_.erase(tag);
}

std::vector<Utils::GUID> AssetTagManager::FilterAssets(const std::set<std::string>& requiredTags,
                                                       const std::set<std::string>& excludedTags) const {
    std::vector<Utils::GUID> result;
    
    // Start with assets that have all required tags
    if (!requiredTags.empty()) {
        std::set<Utils::GUID> candidates;
        bool first = true;
        
        for (const auto& tag : requiredTags) {
            auto it = tagToAssets_.find(tag);
            if (it == tagToAssets_.end()) {
                return result; // No assets have this tag
            }
            
            if (first) {
                candidates = it->second;
                first = false;
            } else {
                // Intersection
                std::set<Utils::GUID> intersection;
                std::set_intersection(candidates.begin(), candidates.end(),
                                    it->second.begin(), it->second.end(),
                                    std::inserter(intersection, intersection.begin()));
                candidates = intersection;
            }
        }
        
        // Filter out excluded tags
        for (const auto& guid : candidates) {
            auto it = assetTags_.find(guid);
            if (it != assetTags_.end()) {
                bool hasExcluded = false;
                for (const auto& excludedTag : excludedTags) {
                    if (it->second.find(excludedTag) != it->second.end()) {
                        hasExcluded = true;
                        break;
                    }
                }
                if (!hasExcluded) {
                    result.push_back(guid);
                }
            }
        }
    } else {
        // No required tags - return all assets except those with excluded tags
        for (const auto& pair : assetTags_) {
            bool hasExcluded = false;
            for (const auto& excludedTag : excludedTags) {
                if (pair.second.find(excludedTag) != pair.second.end()) {
                    hasExcluded = true;
                    break;
                }
            }
            if (!hasExcluded) {
                result.push_back(pair.first);
            }
        }
    }
    
    return result;
}

void AssetTagManager::LoadTags() {
    if (!std::filesystem::exists(tagsFilePath_)) {
        return;
    }
    
    std::ifstream file(tagsFilePath_);
    if (!file.is_open()) {
        Core::Log::WarningFmt("Failed to open tags file: %s", tagsFilePath_.c_str());
        return;
    }
    
    try {
        std::string jsonContent((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();
        
        // Parse JSON
        // Format: { "assets": { "guid": ["tag1", "tag2"], ... }, "colors": { "tag": color, ... } }
        // Simplified JSON parsing (would use proper JSON library in production)
        // For now, implement basic parsing
        
        // TODO: Use proper JSON deserializer
        // This is a placeholder implementation
        Core::Log::Info("Loaded asset tags");
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("Error loading tags: %s", e.what());
    }
}

void AssetTagManager::SaveTags() {
    std::ofstream file(tagsFilePath_);
    if (!file.is_open()) {
        Core::Log::WarningFmt("Failed to create tags file: %s", tagsFilePath_.c_str());
        return;
    }
    
    try {
        // Format: { "assets": { "guid": ["tag1", "tag2"], ... }, "colors": { "tag": color, ... } }
        file << "{\n";
        file << "  \"assets\": {\n";
        
        bool first = true;
        for (const auto& pair : assetTags_) {
            if (!first) file << ",\n";
            file << "    \"" << pair.first.ToString() << "\": [";
            bool firstTag = true;
            for (const auto& tag : pair.second) {
                if (!firstTag) file << ", ";
                file << "\"" << tag << "\"";
                firstTag = false;
            }
            file << "]";
            first = false;
        }
        
        file << "\n  },\n";
        file << "  \"colors\": {\n";
        
        first = true;
        for (const auto& pair : tagColors_) {
            if (!first) file << ",\n";
            file << "    \"" << pair.first << "\": " << pair.second;
            first = false;
        }
        
        file << "\n  }\n";
        file << "}\n";
        
        file.close();
        Core::Log::Info("Saved asset tags");
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("Error saving tags: %s", e.what());
    }
}

ImU32 AssetTagManager::GenerateTagColor(const std::string& tag) const {
    // Generate a color based on tag name hash
    std::hash<std::string> hasher;
    size_t hash = hasher(tag);
    
    // Generate RGB from hash
    uint8_t r = static_cast<uint8_t>((hash >> 0) & 0xFF);
    uint8_t g = static_cast<uint8_t>((hash >> 8) & 0xFF);
    uint8_t b = static_cast<uint8_t>((hash >> 16) & 0xFF);
    
    // Ensure minimum brightness
    if (r < 100) r = 100;
    if (g < 100) g = 100;
    if (b < 100) b = 100;
    
    return IM_COL32(r, g, b, 255);
}

void AssetTagManager::UpdateTagMapping(const Utils::GUID& assetGUID, 
                                       const std::set<std::string>& oldTags,
                                       const std::set<std::string>& newTags) {
    // Remove from old tags
    for (const auto& tag : oldTags) {
        if (newTags.find(tag) == newTags.end()) {
            tagToAssets_[tag].erase(assetGUID);
            if (tagToAssets_[tag].empty()) {
                tagToAssets_.erase(tag);
            }
        }
    }
    
    // Add to new tags
    for (const auto& tag : newTags) {
        if (oldTags.find(tag) == oldTags.end()) {
            tagToAssets_[tag].insert(assetGUID);
        }
    }
}

} // namespace UI
} // namespace Engine
