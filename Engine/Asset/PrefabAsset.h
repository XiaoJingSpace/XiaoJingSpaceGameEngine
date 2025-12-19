#pragma once

#include "Asset.h"
#include "../Core/GameObject/GameObjectData.h"
#include "../Core/Serialization/SerializationFormat.h"
#include "../Core/Math/Vector3d.h"
#include "../Core/Math/Quaterniond.h"
#include <string>
#include <memory>

namespace Engine {
namespace Core {
    class GameObject;
    class Scene;
}

namespace Asset {

/**
 * @brief Unity-style Prefab Asset
 * 
 * Represents a prefab resource that can be instantiated in scenes
 */
class PrefabAsset : public Asset {
public:
    PrefabAsset();
    ~PrefabAsset() override;
    
    /**
     * @brief Create PrefabAsset from GameObject
     */
    static std::shared_ptr<PrefabAsset> CreateFromGameObject(Core::GameObject* root);
    
    /**
     * @brief Instantiate prefab in scene
     */
    Core::GameObject* Instantiate(Core::Scene* scene, Core::GameObject* parent = nullptr);
    
    /**
     * @brief Instantiate prefab with position and rotation
     */
    Core::GameObject* Instantiate(Core::Scene* scene, 
                                  const Math::Vector3d& position,
                                  const Math::Quaterniond& rotation,
                                  Core::GameObject* parent = nullptr);
    
    /**
     * @brief Get root GameObject data
     */
    const Core::GameObjectData& GetRootData() const { return m_rootData; }
    Core::GameObjectData& GetRootData() { return m_rootData; }
    
    /**
     * @brief Save prefab to file
     */
    bool SaveToFile(const std::string& path, 
                   Serialization::SerializationFormat format = Serialization::SerializationFormat::JSON);
    
    /**
     * @brief Load prefab from file
     */
    bool LoadFromFile(const std::string& path);
    
    /**
     * @brief Asset type
     */
    std::string GetAssetType() const override { return "Prefab"; }

private:
    Core::GameObjectData m_rootData;  // Serialized GameObject data
};

} // namespace Asset
} // namespace Engine
