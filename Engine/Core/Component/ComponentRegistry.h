#pragma once

#include "../Serialization/Serializer.h"
#include "../Serialization/Deserializer.h"
#include "../Serialization/ISerializable.h"
#include <string>
#include <functional>
#include <unordered_map>
#include <memory>
#include <typeindex>
#include <typeinfo>

// Forward declarations (these are in Engine namespace, not Engine::Core)
namespace Engine {
    class Component;
    class GameObject;
}

namespace Engine {
namespace Core {

/**
 * @brief Component serialization functions
 */
struct ComponentSerialization {
    ::std::function<void(Engine::Component*, Serialization::Serializer&)> serializeFunc;
    ::std::function<Engine::Component*(Engine::GameObject*, Serialization::Deserializer&)> deserializeFunc;
    ::std::function<Engine::Component*(Engine::GameObject*)> createFunc;
};

/**
 * @brief Component Registry
 * 
 * Registers Component types for serialization/deserialization
 */
class ComponentRegistry {
public:
    static ComponentRegistry& GetInstance();
    
    /**
     * @brief Register a Component type
     */
    template<typename T>
    void Register(const ::std::string& typeName);
    
    /**
     * @brief Register with custom serialization functions
     */
    void Register(const ::std::string& typeName, const ComponentSerialization& serialization);
    
    /**
     * @brief Serialize Component
     */
    bool SerializeComponent(Engine::Component* component, const ::std::string& typeName, Serialization::Serializer& serializer);
    
    /**
     * @brief Deserialize Component
     */
    Engine::Component* DeserializeComponent(Engine::GameObject* gameObject, const ::std::string& typeName, Serialization::Deserializer& deserializer);
    
    /**
     * @brief Create Component by type name
     */
    Engine::Component* CreateComponent(Engine::GameObject* gameObject, const ::std::string& typeName);
    
    /**
     * @brief Get Component type name from instance
     */
    ::std::string GetComponentTypeName(Engine::Component* component) const;
    
    /**
     * @brief Check if type is registered
     */
    bool IsRegistered(const ::std::string& typeName) const;

private:
    ComponentRegistry() = default;
    ~ComponentRegistry() = default;
    ComponentRegistry(const ComponentRegistry&) = delete;
    ComponentRegistry& operator=(const ComponentRegistry&) = delete;
    
    ::std::unordered_map<::std::string, ComponentSerialization> m_registry;
    ::std::unordered_map<const ::std::type_info*, ::std::string> m_typeNameMap;
};

// Template implementation
template<typename T>
void ComponentRegistry::Register(const ::std::string& typeName) {
    ComponentSerialization serialization;
    
    serialization.serializeFunc = [](Engine::Component* comp, Serialization::Serializer& ser) {
        // Check if component implements ISerializable
        auto* serializable = dynamic_cast<Serialization::ISerializable*>(comp);
        if (serializable) {
            serializable->Serialize(ser);
        }
    };
    
    serialization.deserializeFunc = [](Engine::GameObject* go, Serialization::Deserializer& deser) -> Engine::Component* {
        T* comp = go->AddComponent<T>();
        if (comp) {
            // Check if component implements ISerializable
            auto* serializable = dynamic_cast<Serialization::ISerializable*>(comp);
            if (serializable) {
                serializable->Deserialize(deser);
            }
        }
        return comp;
    };
    
    serialization.createFunc = [](Engine::GameObject* go) -> Engine::Component* {
        return go->AddComponent<T>();
    };
    
    m_registry[typeName] = serialization;
    m_typeNameMap[&typeid(T)] = typeName;
}

} // namespace Core
} // namespace Engine
