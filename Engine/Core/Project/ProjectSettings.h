#pragma once

#include "../Serialization/ISerializable.h"
#include <string>

namespace Engine {
namespace Core {
namespace Project {

/**
 * @brief Project Settings
 * 
 * Manages project-wide configuration
 */
class ProjectSettings : public Serialization::ISerializable {
public:
    static ProjectSettings& GetInstance();
    
    // Project info
    std::string projectName = "New Project";
    std::string projectVersion = "1.0.0";
    std::string companyName = "My Company";
    
    // Default scene
    std::string defaultScenePath = "";
    
    // Asset paths
    std::string assetsPath = "Assets";
    std::string libraryPath = "Library";
    std::string tempPath = "Temp";
    
    // Platform settings
    std::string targetPlatform = "Windows";
    
    // Serialization
    void Serialize(Serialization::Serializer& serializer) override;
    void Deserialize(Serialization::Deserializer& deserializer) override;
    
    // Load/Save
    bool LoadFromFile(const std::string& path);
    bool SaveToFile(const std::string& path);
    
    // Get settings file path
    std::string GetSettingsPath() const { return settingsPath_; }

private:
    ProjectSettings() = default;
    ~ProjectSettings() = default;
    ProjectSettings(const ProjectSettings&) = delete;
    ProjectSettings& operator=(const ProjectSettings&) = delete;
    
    std::string settingsPath_ = "ProjectSettings.json";
};

} // namespace Project
} // namespace Core
} // namespace Engine
