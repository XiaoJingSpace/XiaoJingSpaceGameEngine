#include "GameObjectSerializer.h"
#include "GameObject.h"
#include "GameObjectData.h"
#include "../Scene/Scene.h"
#include "../Serialization/JSONSerializer.h"
#include "../Serialization/BinarySerializer.h"
#include "../Serialization/SerializationFormat.h"
#include "../Platform/PlatformManager.h"
#include <fstream>
#include <sstream>

namespace Engine {
namespace Core {

std::unique_ptr<GameObjectData> GameObjectSerializer::Serialize(GameObject* gameObject) {
    return GameObjectData::CreateFromGameObject(gameObject);
}

GameObject* GameObjectSerializer::Deserialize(const GameObjectData& data, Scene* scene, GameObject* parent) {
    return data.CreateGameObject(scene, parent);
}

bool GameObjectSerializer::SaveToFile(GameObject* gameObject, const std::string& filePath,
                                      Serialization::SerializationFormat format) {
    auto data = Serialize(gameObject);
    if (!data) {
        return false;
    }
    
    if (format == Serialization::SerializationFormat::JSON) {
        Serialization::JSONSerializer serializer;
        data->Serialize(serializer);
        
        std::ofstream file(filePath);
        if (!file.is_open()) {
            return false;
        }
        file << serializer.GetJSONString();
        file.close();
        return true;
    } else {
        Serialization::BinarySerializer serializer;
        data->Serialize(serializer);
        return serializer.SaveToFile(filePath);
    }
}

std::unique_ptr<GameObjectData> GameObjectSerializer::LoadFromFile(const std::string& filePath) {
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(filePath)) {
        return nullptr;
    }
    
    // Detect format from extension
    std::string ext = filePath.substr(filePath.find_last_of('.') + 1);
    bool isBinary = (ext == "bin" || ext == "binary");
    
    auto data = std::make_unique<GameObjectData>();
    
    if (isBinary) {
        Serialization::BinaryDeserializer deserializer(filePath);
        if (!deserializer.LoadFromFile(filePath)) {
            return nullptr;
        }
        data->Deserialize(deserializer);
    } else {
        // Read JSON file
        std::ifstream file(filePath);
        if (!file.is_open()) {
            return nullptr;
        }
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        file.close();
        
        Serialization::JSONDeserializer deserializer(buffer.str());
        if (!deserializer.LoadFromString(buffer.str())) {
            return nullptr;
        }
        data->Deserialize(deserializer);
    }
    
    return data;
}

std::string GameObjectSerializer::SerializeToString(GameObject* gameObject) {
    auto data = Serialize(gameObject);
    if (!data) {
        return "{}";
    }
    
    Serialization::JSONSerializer serializer;
    data->Serialize(serializer);
    return serializer.GetJSONString();
}

std::unique_ptr<GameObjectData> GameObjectSerializer::DeserializeFromString(const std::string& jsonString) {
    auto data = std::make_unique<GameObjectData>();
    
    Serialization::JSONDeserializer deserializer(jsonString);
    if (!deserializer.LoadFromString(jsonString)) {
        return nullptr;
    }
    
    data->Deserialize(deserializer);
    return data;
}

} // namespace Core
} // namespace Engine
