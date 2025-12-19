#pragma once

#include "../Math/Vector3d.h"
#include "../Math/Quaterniond.h"
#include "../Utils/GUID.h"
#include "../Serialization/ISerializable.h"
#include <string>
#include <vector>
#include <map>
#include <memory>

namespace Engine {
namespace Core {

// Forward declarations
class GameObject;
class Component;

/**
 * @brief Component data for serialization
 */
struct ComponentData {
    std::string typeName;
    std::map<std::string, std::string> properties;  // Key-value pairs (serialized as strings)
    
    ComponentData() = default;
    ComponentData(const std::string& type) : typeName(type) {}
};

/**
 * @brief GameObject data for serialization
 * 
 * Contains all data needed to recreate a GameObject
 */
struct GameObjectData : public Serialization::ISerializable {
    // Basic properties
    std::string name;
    bool active = true;
    int layer = 0;
    std::string tag = "Untagged";
    Utils::GUID guid;
    
    // Transform
    Math::Vector3d localPosition = Math::Vector3d::zero;
    Math::Quaterniond localRotation = Math::Quaterniond::identity;
    Math::Vector3d localScale = Math::Vector3d::one;
    
    // Components (excluding Transform which is always present)
    std::vector<ComponentData> components;
    
    // Children
    std::vector<std::unique_ptr<GameObjectData>> children;
    
    // Prefab reference (if this is a prefab instance)
    Utils::GUID prefabGUID;
    bool isPrefabInstance = false;
    
    // Serialization
    void Serialize(Serialization::Serializer& serializer) override;
    void Deserialize(Serialization::Deserializer& deserializer) override;
    
    // Create from GameObject
    static std::unique_ptr<GameObjectData> CreateFromGameObject(GameObject* gameObject);
    
    // Create GameObject from data
    GameObject* CreateGameObject(class Scene* scene, GameObject* parent = nullptr) const;
};

} // namespace Core
} // namespace Engine
