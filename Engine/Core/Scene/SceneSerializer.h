#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <memory>

// Include Engine headers AFTER standard library
#include "../Serialization/SerializationFormat.h"

// Forward declarations (Scene is in Engine namespace, not Engine::Core)
namespace Engine {
    class Scene;
}

namespace Engine {
namespace Core {

/**
 * @brief Scene Serializer
 * 
 * Handles saving and loading scenes
 */
class SceneSerializer {
public:
    /**
     * @brief Save scene to file
     */
    static bool SaveScene(Engine::Scene* scene, const std::string& path,
                         Serialization::SerializationFormat format = Serialization::SerializationFormat::JSON);
    
    /**
     * @brief Load scene from file
     */
    static Engine::Scene* LoadScene(const std::string& path);
    
    /**
     * @brief Serialize scene to string (JSON)
     */
    static std::string SerializeToString(Engine::Scene* scene);
    
    /**
     * @brief Deserialize scene from string (JSON)
     */
    static Engine::Scene* DeserializeFromString(const std::string& jsonString);
};

} // namespace Core
} // namespace Engine
