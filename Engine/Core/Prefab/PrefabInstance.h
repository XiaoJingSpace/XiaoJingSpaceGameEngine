#pragma once

#include "../Utils/GUID.h"
#include <string>

namespace Engine {
namespace Core {

// Forward declarations
class GameObject;

/**
 * @brief Prefab instance information
 * 
 * Tracks the connection between a GameObject instance and its PrefabAsset
 */
struct PrefabInstance {
    Utils::GUID prefabGUID;  // GUID of the PrefabAsset
    GameObject* instanceRoot = nullptr;  // Root GameObject of the instance
    
    PrefabInstance() = default;
    PrefabInstance(const Utils::GUID& guid, GameObject* root) 
        : prefabGUID(guid), instanceRoot(root) {}
};

} // namespace Core
} // namespace Engine
