#pragma once

#include "../Utils/GUID.h"
#include "../GameObject/GameObject.h"
#include <string>
#include <memory>

namespace Engine {
namespace Asset {
    class PrefabAsset;
}

namespace Core {

/**
 * @brief Prefab Connection
 * 
 * Manages the connection between a GameObject instance and its PrefabAsset
 * Supports Apply and Revert operations
 */
class PrefabConnection {
public:
    PrefabConnection();
    ~PrefabConnection();
    
    /**
     * @brief Create connection for a GameObject instance
     */
    static std::unique_ptr<PrefabConnection> Create(GameObject* instance, 
                                                   std::shared_ptr<Asset::PrefabAsset> prefab);
    
    /**
     * @brief Get prefab asset
     */
    std::shared_ptr<Asset::PrefabAsset> GetPrefab() const { return m_prefab; }
    
    /**
     * @brief Get instance root GameObject
     */
    GameObject* GetInstanceRoot() const { return m_instanceRoot; }
    
    /**
     * @brief Check if instance has overrides
     */
    bool HasOverrides() const;
    
    /**
     * @brief Apply instance changes to prefab
     */
    bool Apply();
    
    /**
     * @brief Revert instance to prefab state
     */
    bool Revert();
    
    /**
     * @brief Check if GameObject is part of this prefab instance
     */
    bool IsPartOfInstance(GameObject* gameObject) const;
    
    /**
     * @brief Get prefab GUID
     */
    Utils::GUID GetPrefabGUID() const { return m_prefabGUID; }

private:
    Utils::GUID m_prefabGUID;
    std::shared_ptr<Asset::PrefabAsset> m_prefab;
    GameObject* m_instanceRoot = nullptr;
    
    PrefabConnection(GameObject* instance, std::shared_ptr<Asset::PrefabAsset> prefab);
    
    // Helper methods
    bool CompareWithPrefab() const;
    void CollectOverrides();
};

} // namespace Core
} // namespace Engine
