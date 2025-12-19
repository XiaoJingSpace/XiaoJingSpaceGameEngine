#pragma once

#include "Component.h"
#include "../Serialization/Serializer.h"
#include "../Serialization/Deserializer.h"
#include <string>
#include <vector>

namespace Engine {
    class GameObject;
namespace Core {

/**
 * @brief Component Serializer
 * 
 * Provides utilities for serializing and deserializing Components
 */
class ComponentSerializer {
public:
    /**
     * @brief Serialize all components from GameObject
     */
    static void SerializeComponents(Engine::GameObject* gameObject, Serialization::Serializer& serializer);
    
    /**
     * @brief Deserialize components to GameObject
     */
    static void DeserializeComponents(Engine::GameObject* gameObject, Serialization::Deserializer& deserializer);
    
    /**
     * @brief Serialize a single Component
     */
    static bool SerializeComponent(Component* component, Serialization::Serializer& serializer);
    
    /**
     * @brief Deserialize a single Component
     */
    static Component* DeserializeComponent(Engine::GameObject* gameObject, const ::std::string& typeName,
                                          Serialization::Deserializer& deserializer);
};

} // namespace Core
} // namespace Engine
