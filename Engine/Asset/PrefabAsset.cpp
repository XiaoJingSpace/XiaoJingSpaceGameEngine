#include "PrefabAsset.h"
#include "../Core/GameObject/GameObject.h"
#include "../Core/GameObject/GameObjectSerializer.h"
#include "../Core/GameObject/GameObjectData.h"
#include "../Core/Scene/Scene.h"
#include "../Core/Serialization/SerializationFormat.h"
#include "../Platform/PlatformManager.h"
#include "../Core/Serialization/JSONSerializer.h"
#include "../Core/Serialization/BinarySerializer.h"
#include <fstream>
#include <sstream>

namespace Engine {
namespace Asset {

PrefabAsset::PrefabAsset() {
}

PrefabAsset::~PrefabAsset() {
}

std::shared_ptr<PrefabAsset> PrefabAsset::CreateFromGameObject(Core::GameObject* root) {
    if (!root) {
        return nullptr;
    }
    
    auto prefab = std::make_shared<PrefabAsset>();
    
    // Serialize GameObject to data
    auto data = Core::GameObjectData::CreateFromGameObject(root);
    if (!data) {
        return nullptr;
    }
    
    prefab->m_rootData = *data;
    prefab->SetName(root->GetName());
    
    return prefab;
}

Core::GameObject* PrefabAsset::Instantiate(Core::Scene* scene, Core::GameObject* parent) {
    if (!scene) {
        return nullptr;
    }
    
    return m_rootData.CreateGameObject(scene, parent);
}

Core::GameObject* PrefabAsset::Instantiate(Core::Scene* scene,
                                           const Math::Vector3d& position,
                                           const Math::Quaterniond& rotation,
                                           Core::GameObject* parent) {
    Core::GameObject* instance = Instantiate(scene, parent);
    if (!instance) {
        return nullptr;
    }
    
    // Set position and rotation
    auto* transform = instance->GetTransform();
    if (transform) {
        transform->localPosition = position;
        transform->localRotation = rotation;
    }
    
    return instance;
}

bool PrefabAsset::SaveToFile(const std::string& path, Serialization::SerializationFormat format) {
    SetPath(path);
    
    if (format == Serialization::SerializationFormat::JSON) {
        Serialization::JSONSerializer serializer;
        m_rootData.Serialize(serializer);
        
        std::ofstream file(path);
        if (!file.is_open()) {
            return false;
        }
        file << serializer.GetJSONString();
        file.close();
        return true;
    } else {
        Serialization::BinarySerializer serializer;
        m_rootData.Serialize(serializer);
        return serializer.SaveToFile(path);
    }
}

bool PrefabAsset::LoadFromFile(const std::string& path) {
    SetPath(path);
    
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(path)) {
        return false;
    }
    
    // Detect format from extension
    std::string ext = path.substr(path.find_last_of('.') + 1);
    bool isBinary = (ext == "bin" || ext == "binary");
    
    if (isBinary) {
        Serialization::BinaryDeserializer deserializer(path);
        if (!deserializer.LoadFromFile(path)) {
            return false;
        }
        m_rootData.Deserialize(deserializer);
    } else {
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
        m_rootData.Deserialize(deserializer);
    }
    
    SetLoaded(true);
    return true;
}

} // namespace Asset
} // namespace Engine
