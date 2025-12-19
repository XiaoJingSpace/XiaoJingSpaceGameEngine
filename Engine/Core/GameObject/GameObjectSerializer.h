#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <memory>

// Include Engine headers AFTER standard library
#include "GameObjectData.h"
#include "../Serialization/Serializer.h"
#include "../Serialization/Deserializer.h"
#include "../Serialization/SerializationFormat.h"

namespace Engine {
namespace Core {

// Forward declarations
class GameObject;
class Scene;

/**
 * @brief GameObject Serializer
 * 
 * Provides utilities for serializing and deserializing GameObjects
 */
class GameObjectSerializer {
public:
    /**
     * @brief Serialize GameObject to data structure
     */
    static std::unique_ptr<GameObjectData> Serialize(GameObject* gameObject);
    
    /**
     * @brief Deserialize GameObject from data structure
     */
    static GameObject* Deserialize(const GameObjectData& data, Scene* scene, GameObject* parent = nullptr);
    
    /**
     * @brief Save GameObject to file
     */
    static bool SaveToFile(GameObject* gameObject, const std::string& filePath, 
                          Serialization::SerializationFormat format = Serialization::SerializationFormat::JSON);
    
    /**
     * @brief Load GameObject from file
     */
    static std::unique_ptr<GameObjectData> LoadFromFile(const std::string& filePath);
    
    /**
     * @brief Serialize GameObject to string (JSON)
     */
    static std::string SerializeToString(GameObject* gameObject);
    
    /**
     * @brief Deserialize GameObject from string (JSON)
     */
    static std::unique_ptr<GameObjectData> DeserializeFromString(const std::string& jsonString);
};

} // namespace Core
} // namespace Engine
