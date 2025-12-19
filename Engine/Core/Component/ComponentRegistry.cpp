#include "ComponentRegistry.h"
#include "Component.h"
#include "../GameObject/GameObject.h"

namespace Engine {
namespace Core {

ComponentRegistry& ComponentRegistry::GetInstance() {
    static ComponentRegistry instance;
    return instance;
}

void ComponentRegistry::Register(const ::std::string& typeName, const ComponentSerialization& serialization) {
    m_registry[typeName] = serialization;
}

bool ComponentRegistry::SerializeComponent(Engine::Component* component, const ::std::string& typeName, 
                                           Serialization::Serializer& serializer) {
    auto it = m_registry.find(typeName);
    if (it != m_registry.end() && it->second.serializeFunc) {
        it->second.serializeFunc(component, serializer);
        return true;
    }
    return false;
}

Engine::Component* ComponentRegistry::DeserializeComponent(Engine::GameObject* gameObject, const ::std::string& typeName,
                                                    Serialization::Deserializer& deserializer) {
    auto it = m_registry.find(typeName);
    if (it != m_registry.end() && it->second.deserializeFunc) {
        return it->second.deserializeFunc(gameObject, deserializer);
    }
    return nullptr;
}

Engine::Component* ComponentRegistry::CreateComponent(Engine::GameObject* gameObject, const ::std::string& typeName) {
    auto it = m_registry.find(typeName);
    if (it != m_registry.end() && it->second.createFunc) {
        return it->second.createFunc(gameObject);
    }
    return nullptr;
}

::std::string ComponentRegistry::GetComponentTypeName(Engine::Component* component) const {
    if (!component) return "";
    
    const ::std::type_info& typeInfo = typeid(*component);
    auto it = m_typeNameMap.find(&typeInfo);
    if (it != m_typeNameMap.end()) {
        return it->second;
    }
    
    // Fallback: use type_info name
    return typeInfo.name();
}

bool ComponentRegistry::IsRegistered(const ::std::string& typeName) const {
    return m_registry.find(typeName) != m_registry.end();
}

} // namespace Core
} // namespace Engine
