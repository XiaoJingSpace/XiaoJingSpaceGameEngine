#include "GameObjectData.h"
#include "GameObject.h"
#include "../Scene/Scene.h"
#include "../Component/Component.h"
#include "../Utils/GUID.h"
#include "../Serialization/Serializer.h"
#include "../Serialization/Deserializer.h"
#include <sstream>

namespace Engine {
namespace Core {

void GameObjectData::Serialize(Serialization::Serializer& serializer) {
    serializer.BeginObject("GameObject");
    
    serializer.WriteString("name", name);
    serializer.WriteBool("active", active);
    serializer.WriteInt("layer", layer);
    serializer.WriteString("tag", tag);
    serializer.WriteString("guid", guid.ToString());
    
    // Transform
    serializer.BeginObject("transform");
    serializer.WriteVector3d("localPosition", localPosition);
    serializer.WriteQuaterniond("localRotation", localRotation);
    serializer.WriteVector3d("localScale", localScale);
    serializer.EndObject();
    
    // Components
    serializer.BeginArray("components");
    for (const auto& comp : components) {
        serializer.BeginObject("");
        serializer.WriteString("typeName", comp.typeName);
        serializer.BeginObject("properties");
        for (const auto& prop : comp.properties) {
            serializer.WriteString(prop.first, prop.second);
        }
        serializer.EndObject();
        serializer.EndObject();
    }
    serializer.EndArray();
    
    // Children
    serializer.BeginArray("children");
    for (const auto& child : children) {
        if (child) {
            child->Serialize(serializer);
        }
    }
    serializer.EndArray();
    
    // Prefab reference
    serializer.WriteBool("isPrefabInstance", isPrefabInstance);
    if (isPrefabInstance) {
        serializer.WriteString("prefabGUID", prefabGUID.ToString());
    }
    
    serializer.EndObject();
}

void GameObjectData::Deserialize(Serialization::Deserializer& deserializer) {
    if (!deserializer.BeginObject("GameObject")) {
        return;
    }
    
    deserializer.ReadString("name", name);
    deserializer.ReadBool("active", active);
    deserializer.ReadInt("layer", layer);
    deserializer.ReadString("tag", tag);
    
    std::string guidStr;
    if (deserializer.ReadString("guid", guidStr)) {
        guid = Utils::GUID::FromString(guidStr);
    }
    
    // Transform
    if (deserializer.BeginObject("transform")) {
        deserializer.ReadVector3d("localPosition", localPosition);
        deserializer.ReadQuaterniond("localRotation", localRotation);
        deserializer.ReadVector3d("localScale", localScale);
        deserializer.EndObject();
    }
    
    // Components
    if (deserializer.BeginArray("components")) {
        size_t compCount = deserializer.GetArraySize();
        components.reserve(compCount);
        
        for (size_t i = 0; i < compCount; ++i) {
            if (deserializer.BeginObject("")) {
                ComponentData compData;
                deserializer.ReadString("typeName", compData.typeName);
                
                if (deserializer.BeginObject("properties")) {
                    // Read properties (simplified - would need type info for proper deserialization)
                    // TODO: Implement proper property deserialization
                    deserializer.EndObject();
                }
                
                components.push_back(compData);
                deserializer.EndObject();
            }
        }
        deserializer.EndArray();
    }
    
    // Children
    if (deserializer.BeginArray("children")) {
        size_t childCount = deserializer.GetArraySize();
        children.reserve(childCount);
        
        for (size_t i = 0; i < childCount; ++i) {
            auto childData = std::make_unique<GameObjectData>();
            childData->Deserialize(deserializer);
            children.push_back(std::move(childData));
        }
        deserializer.EndArray();
    }
    
    // Prefab reference
    deserializer.ReadBool("isPrefabInstance", isPrefabInstance);
    if (isPrefabInstance) {
        std::string prefabGUIDStr;
        if (deserializer.ReadString("prefabGUID", prefabGUIDStr)) {
            prefabGUID = Utils::GUID::FromString(prefabGUIDStr);
        }
    }
    
    deserializer.EndObject();
}

std::unique_ptr<GameObjectData> GameObjectData::CreateFromGameObject(GameObject* gameObject) {
    if (!gameObject) {
        return nullptr;
    }
    
    auto data = std::make_unique<GameObjectData>();
    
    // Basic properties
    data->name = gameObject->GetName();
    data->active = gameObject->IsActive();
    data->layer = gameObject->GetLayer();
    data->tag = gameObject->GetTag();
    data->guid = Utils::GUID::Generate();  // Generate new GUID for instance
    
    // Transform
    auto* transform = gameObject->GetTransform();
    if (transform) {
        data->localPosition = transform->localPosition;
        data->localRotation = transform->localRotation;
        data->localScale = transform->localScale;
    }
    
    // Components (simplified - would need ComponentRegistry for full serialization)
    // TODO: Implement full component serialization
    
    // Children
    for (size_t i = 0; i < gameObject->GetChildCount(); ++i) {
        GameObject* child = gameObject->GetChild(i);
        if (child) {
            auto childData = CreateFromGameObject(child);
            if (childData) {
                data->children.push_back(std::move(childData));
            }
        }
    }
    
    return data;
}

GameObject* GameObjectData::CreateGameObject(Scene* scene, GameObject* parent) const {
    if (!scene) {
        return nullptr;
    }
    
    // Create GameObject
    GameObject* gameObject = scene->CreateGameObject(name);
    if (!gameObject) {
        return nullptr;
    }
    
    // Set properties
    gameObject->SetActive(active);
    gameObject->SetLayer(layer);
    gameObject->SetTag(tag);
    
    // Set Transform
    auto* transform = gameObject->GetTransform();
    if (transform) {
        transform->localPosition = localPosition;
        transform->localRotation = localRotation;
        transform->localScale = localScale;
    }
    
    // Set parent
    if (parent) {
        gameObject->SetParent(parent, false);
    }
    
    // Add components (simplified - would need ComponentRegistry)
    // TODO: Implement full component deserialization
    
    // Create children
    for (const auto& childData : children) {
        if (childData) {
            childData->CreateGameObject(scene, gameObject);
        }
    }
    
    return gameObject;
}

} // namespace Core
} // namespace Engine
