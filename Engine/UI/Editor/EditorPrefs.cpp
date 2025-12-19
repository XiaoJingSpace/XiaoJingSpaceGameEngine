#include "EditorPrefs.h"
#include "../../Core/Serialization/JSONSerializer.h"
#include "../../Core/Serialization/JSONDeserializer.h"
#include "../../Core/Log.h"
#include "../../Core/Project/ProjectSettings.h"
#include <fstream>
#include <filesystem>
#include <unordered_map>

namespace Engine {
namespace UI {

// In-memory preferences storage
static std::unordered_map<std::string, int> intPrefs_;
static std::unordered_map<std::string, float> floatPrefs_;
static std::unordered_map<std::string, std::string> stringPrefs_;
static std::unordered_map<std::string, bool> boolPrefs_;
static bool preferencesLoaded_ = false;

std::string EditorPrefs::GetPreferencesPath() {
    // Store in Library/EditorPrefs.json
    auto& projectSettings = Core::Project::ProjectSettings::GetInstance();
    std::string projectPath = projectSettings.GetProjectPath();
    if (projectPath.empty()) {
        projectPath = ".";
    }
    
    std::filesystem::path libPath = std::filesystem::path(projectPath) / "Library";
    if (!std::filesystem::exists(libPath)) {
        std::filesystem::create_directories(libPath);
    }
    
    return (libPath / "EditorPrefs.json").string();
}

void EditorPrefs::Load() {
    if (preferencesLoaded_) {
        return;
    }
    
    std::string prefsPath = GetPreferencesPath();
    if (!std::filesystem::exists(prefsPath)) {
        preferencesLoaded_ = true;
        return;
    }
    
    try {
        std::ifstream file(prefsPath);
        if (!file.is_open()) {
            preferencesLoaded_ = true;
            return;
        }
        
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();
        
        if (content.empty()) {
            preferencesLoaded_ = true;
            return;
        }
        
        Serialization::JSONDeserializer deserializer(content);
        if (deserializer.BeginObject("EditorPrefs")) {
            // Load int preferences
            if (deserializer.BeginObject("Int")) {
                // Iterate through all keys (simplified - would need key iteration in JSONDeserializer)
                // For now, we'll use a placeholder approach
                deserializer.EndObject();
            }
            
            // Load float preferences
            if (deserializer.BeginObject("Float")) {
                deserializer.EndObject();
            }
            
            // Load string preferences
            if (deserializer.BeginObject("String")) {
                deserializer.EndObject();
            }
            
            // Load bool preferences
            if (deserializer.BeginObject("Bool")) {
                deserializer.EndObject();
            }
            
            deserializer.EndObject();
        }
        
        preferencesLoaded_ = true;
    } catch (...) {
        Core::Log::Warning("Failed to load editor preferences");
        preferencesLoaded_ = true;
    }
}

void EditorPrefs::Save() {
    std::string prefsPath = GetPreferencesPath();
    
    try {
        Serialization::JSONSerializer serializer;
        serializer.BeginObject("EditorPrefs");
        
        // Save int preferences
        serializer.BeginObject("Int");
        for (const auto& pair : intPrefs_) {
            serializer.WriteInt(pair.first, pair.second);
        }
        serializer.EndObject();
        
        // Save float preferences
        serializer.BeginObject("Float");
        for (const auto& pair : floatPrefs_) {
            serializer.WriteFloat(pair.first, pair.second);
        }
        serializer.EndObject();
        
        // Save string preferences
        serializer.BeginObject("String");
        for (const auto& pair : stringPrefs_) {
            serializer.WriteString(pair.first, pair.second);
        }
        serializer.EndObject();
        
        // Save bool preferences
        serializer.BeginObject("Bool");
        for (const auto& pair : boolPrefs_) {
            serializer.WriteBool(pair.first, pair.second);
        }
        serializer.EndObject();
        
        serializer.EndObject();
        
        std::string json = serializer.GetJSONString();
        
        std::ofstream file(prefsPath);
        if (file.is_open()) {
            file << json;
            file.close();
        }
    } catch (...) {
        Core::Log::Warning("Failed to save editor preferences");
    }
}

void EditorPrefs::SetInt(const std::string& key, int value) {
    Load();
    intPrefs_[key] = value;
    Save();
}

int EditorPrefs::GetInt(const std::string& key, int defaultValue) {
    Load();
    auto it = intPrefs_.find(key);
    if (it != intPrefs_.end()) {
        return it->second;
    }
    return defaultValue;
}

void EditorPrefs::SetFloat(const std::string& key, float value) {
    Load();
    floatPrefs_[key] = value;
    Save();
}

float EditorPrefs::GetFloat(const std::string& key, float defaultValue) {
    Load();
    auto it = floatPrefs_.find(key);
    if (it != floatPrefs_.end()) {
        return it->second;
    }
    return defaultValue;
}

void EditorPrefs::SetString(const std::string& key, const std::string& value) {
    Load();
    stringPrefs_[key] = value;
    Save();
}

std::string EditorPrefs::GetString(const std::string& key, const std::string& defaultValue) {
    Load();
    auto it = stringPrefs_.find(key);
    if (it != stringPrefs_.end()) {
        return it->second;
    }
    return defaultValue;
}

void EditorPrefs::SetBool(const std::string& key, bool value) {
    Load();
    boolPrefs_[key] = value;
    Save();
}

bool EditorPrefs::GetBool(const std::string& key, bool defaultValue) {
    Load();
    auto it = boolPrefs_.find(key);
    if (it != boolPrefs_.end()) {
        return it->second;
    }
    return defaultValue;
}

void EditorPrefs::DeleteKey(const std::string& key) {
    Load();
    intPrefs_.erase(key);
    floatPrefs_.erase(key);
    stringPrefs_.erase(key);
    boolPrefs_.erase(key);
    Save();
}

void EditorPrefs::DeleteAll() {
    intPrefs_.clear();
    floatPrefs_.clear();
    stringPrefs_.clear();
    boolPrefs_.clear();
    Save();
}

bool EditorPrefs::HasKey(const std::string& key) {
    Load();
    return intPrefs_.find(key) != intPrefs_.end() ||
           floatPrefs_.find(key) != floatPrefs_.end() ||
           stringPrefs_.find(key) != stringPrefs_.end() ||
           boolPrefs_.find(key) != boolPrefs_.end();
}

} // namespace UI
} // namespace Engine
