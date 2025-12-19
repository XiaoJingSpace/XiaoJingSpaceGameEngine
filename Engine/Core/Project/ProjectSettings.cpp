#include "ProjectSettings.h"
#include "../Serialization/JSONSerializer.h"
#include "../Serialization/BinarySerializer.h"
#include "../Serialization/Serializer.h"
#include "../Serialization/Deserializer.h"
#include "../Platform/PlatformManager.h"
#include <fstream>
#include <sstream>

namespace Engine {
namespace Core {
namespace Project {

ProjectSettings& ProjectSettings::GetInstance() {
    static ProjectSettings instance;
    return instance;
}

void ProjectSettings::Serialize(Serialization::Serializer& serializer) {
    serializer.BeginObject("ProjectSettings");
    
    serializer.WriteString("projectName", projectName);
    serializer.WriteString("projectVersion", projectVersion);
    serializer.WriteString("companyName", companyName);
    serializer.WriteString("defaultScenePath", defaultScenePath);
    serializer.WriteString("assetsPath", assetsPath);
    serializer.WriteString("libraryPath", libraryPath);
    serializer.WriteString("tempPath", tempPath);
    serializer.WriteString("targetPlatform", targetPlatform);
    
    serializer.EndObject();
}

void ProjectSettings::Deserialize(Serialization::Deserializer& deserializer) {
    if (!deserializer.BeginObject("ProjectSettings")) {
        return;
    }
    
    deserializer.ReadString("projectName", projectName);
    deserializer.ReadString("projectVersion", projectVersion);
    deserializer.ReadString("companyName", companyName);
    deserializer.ReadString("defaultScenePath", defaultScenePath);
    deserializer.ReadString("assetsPath", assetsPath);
    deserializer.ReadString("libraryPath", libraryPath);
    deserializer.ReadString("tempPath", tempPath);
    deserializer.ReadString("targetPlatform", targetPlatform);
    
    deserializer.EndObject();
}

bool ProjectSettings::LoadFromFile(const std::string& path) {
    settingsPath_ = path;
    
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(path)) {
        return false;
    }
    
    // Read JSON file
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    Serialization::JSONDeserializer deserializer(buffer.str());
    if (!deserializer.LoadFromString(buffer.str())) {
        return false;
    }
    
    Deserialize(deserializer);
    return true;
}

bool ProjectSettings::SaveToFile(const std::string& path) {
    settingsPath_ = path;
    
    Serialization::JSONSerializer serializer;
    Serialize(serializer);
    
    std::ofstream file(path);
    if (!file.is_open()) {
        return false;
    }
    
    file << serializer.GetJSONString();
    file.close();
    return true;
}

} // namespace Project
} // namespace Core
} // namespace Engine
