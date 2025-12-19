#include "ComponentSerializer.h"
#include "ComponentRegistry.h"
#include "Component.h"
#include "../GameObject/GameObject.h"
#include "../Transform/Transform.h"
#include <typeindex>

namespace Engine {
namespace Core {

void ComponentSerializer::SerializeComponents(Engine::GameObject* gameObject, Serialization::Serializer& serializer) {
    if (!gameObject) return;
    
    // Get all components (this is a simplified version)
    // In a full implementation, we would iterate through m_components map
    // For now, we'll serialize Transform which is always present
    
    Engine::Transform* transform = gameObject->GetTransform();
    if (transform) {
        serializer.BeginObject("Transform");
        serializer.WriteVector3d("localPosition", transform->localPosition);
        serializer.WriteQuaterniond("localRotation", transform->localRotation);
        serializer.WriteVector3d("localScale", transform->localScale);
        serializer.EndObject();
    }
    
    // TODO: Serialize other components using ComponentRegistry
}

void ComponentSerializer::DeserializeComponents(Engine::GameObject* gameObject, Serialization::Deserializer& deserializer) {
    if (!gameObject) return;
    
    // Deserialize Transform
    if (deserializer.BeginObject("Transform")) {
        Engine::Transform* transform = gameObject->GetTransform();
        if (transform) {
            deserializer.ReadVector3d("localPosition", transform->localPosition);
            deserializer.ReadQuaterniond("localRotation", transform->localRotation);
            deserializer.ReadVector3d("localScale", transform->localScale);
        }
        deserializer.EndObject();
    }
    
    // TODO: Deserialize other components using ComponentRegistry
}

bool ComponentSerializer::SerializeComponent(Component* component, Serialization::Serializer& serializer) {
    if (!component) return false;
    
    auto& registry = ComponentRegistry::GetInstance();
    ::std::string typeName = registry.GetComponentTypeName(component);
    
    if (typeName.empty()) {
        return false;
    }
    
    serializer.BeginObject(typeName);
    bool success = registry.SerializeComponent(component, typeName, serializer);
    serializer.EndObject();
    
    return success;
}

Component* ComponentSerializer::DeserializeComponent(Engine::GameObject* gameObject, const ::std::string& typeName,
                                                      Serialization::Deserializer& deserializer) {
    if (!gameObject) return nullptr;
    
    auto& registry = ComponentRegistry::GetInstance();
    
    if (!deserializer.BeginObject(typeName)) {
        return nullptr;
    }
    
    Component* component = registry.DeserializeComponent(gameObject, typeName, deserializer);
    
    deserializer.EndObject();
    return component;
}

} // namespace Core
} // namespace Engine
