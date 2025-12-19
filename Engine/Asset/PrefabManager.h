#pragma once

#include "PrefabAsset.h"
#include "../Core/Utils/GUID.h"
#include "../Core/GameObject/GameObject.h"
#include "../Core/Prefab/PrefabConnection.h"
#include <string>
#include <memory>
#include <unordered_map>
#include <vector>

namespace Engine {
namespace Core {
    class Scene;
}

namespace Asset {

/**
 * @brief Prefab Manager
 * 
 * Manages prefab resources and instances
 */
class PrefabManager {
public:
    static PrefabManager& GetInstance();
    
    /**
     * @brief Load prefab from file
     */
    std::shared_ptr<PrefabAsset> LoadPrefab(const std::string& path);
    
    /**
     * @brief Get prefab by GUID
     */
    std::shared_ptr<PrefabAsset> GetPrefab(const Utils::GUID& guid) const;
    
    /**
     * @brief Get prefab by path
     */
    std::shared_ptr<PrefabAsset> GetPrefabByPath(const std::string& path) const;
    
    /**
     * @brief Register prefab asset
     */
    void RegisterPrefab(std::shared_ptr<PrefabAsset> prefab);
    
    /**
     * @brief Unregister prefab
     */
    void UnregisterPrefab(const Utils::GUID& guid);
    
    /**
     * @brief Create prefab from GameObject
     */
    std::shared_ptr<PrefabAsset> CreatePrefab(Core::GameObject* root, const std::string& path);
    
    /**
     * @brief Instantiate prefab
     */
    Core::GameObject* InstantiatePrefab(std::shared_ptr<PrefabAsset> prefab, 
                                       Core::Scene* scene,
                                       Core::GameObject* parent = nullptr);
    
    /**
     * @brief Instantiate prefab with transform
     */
    Core::GameObject* InstantiatePrefab(std::shared_ptr<PrefabAsset> prefab,
                                      Core::Scene* scene,
                                      const Math::Vector3d& position,
                                      const Math::Quaterniond& rotation,
                                      Core::GameObject* parent = nullptr);
    
    /**
     * @brief Register prefab instance connection
     */
    void RegisterInstance(Core::GameObject* instance, std::shared_ptr<PrefabAsset> prefab);
    
    /**
     * @brief Get prefab connection for instance
     */
    Core::PrefabConnection* GetConnection(Core::GameObject* instance) const;
    
    /**
     * @brief Unregister instance
     */
    void UnregisterInstance(Core::GameObject* instance);
    
    /**
     * @brief Check if GameObject is a prefab instance
     */
    bool IsPrefabInstance(Core::GameObject* gameObject) const;
    
    /**
     * @brief Clear all prefabs and instances
     */
    void Clear();

private:
    PrefabManager() = default;
    ~PrefabManager() = default;
    PrefabManager(const PrefabManager&) = delete;
    PrefabManager& operator=(const PrefabManager&) = delete;
    
    std::unordered_map<Utils::GUID, std::shared_ptr<PrefabAsset>> m_prefabs;
    std::unordered_map<std::string, Utils::GUID> m_prefabsByPath;
    std::unordered_map<Core::GameObject*, std::unique_ptr<Core::PrefabConnection>> m_instances;
};

} // namespace Asset
} // namespace Engine
