#include "PrefabConnection.h"
#include "../GameObject/GameObject.h"
#include "../GameObject/GameObjectData.h"
#include "../../Asset/PrefabAsset.h"
#include "../Serialization/SerializationFormat.h"
#include <algorithm>

namespace Engine {
namespace Core {

PrefabConnection::PrefabConnection() {
}

PrefabConnection::PrefabConnection(GameObject* instance, std::shared_ptr<Asset::PrefabAsset> prefab)
    : m_prefab(prefab), m_instanceRoot(instance) {
    if (prefab) {
        m_prefabGUID = prefab->GetGUID();
    }
}

PrefabConnection::~PrefabConnection() {
}

std::unique_ptr<PrefabConnection> PrefabConnection::Create(GameObject* instance,
                                                            std::shared_ptr<Asset::PrefabAsset> prefab) {
    if (!instance || !prefab) {
        return nullptr;
    }
    
    return std::make_unique<PrefabConnection>(instance, prefab);
}

bool PrefabConnection::HasOverrides() const {
    if (!m_instanceRoot || !m_prefab) {
        return false;
    }
    
    // Compare instance with prefab data
    return CompareWithPrefab();
}

bool PrefabConnection::Apply() {
    if (!m_instanceRoot || !m_prefab) {
        return false;
    }
    
    // Create new prefab data from instance
    auto newData = GameObjectData::CreateFromGameObject(m_instanceRoot);
    if (!newData) {
        return false;
    }
    
    // Update prefab asset
    const_cast<Asset::PrefabAsset*>(m_prefab.get())->GetRootData() = *newData;
    
    // Save prefab to file if it has a path
    if (!m_prefab->GetPath().empty()) {
        // Determine format from extension
        std::string ext = m_prefab->GetPath().substr(m_prefab->GetPath().find_last_of('.') + 1);
        Serialization::SerializationFormat format = (ext == "bin" || ext == "binary") 
            ? Serialization::SerializationFormat::Binary 
            : Serialization::SerializationFormat::JSON;
        
        m_prefab->SaveToFile(m_prefab->GetPath(), format);
    }
    
    return true;
}

bool PrefabConnection::Revert() {
    if (!m_instanceRoot || !m_prefab) {
        return false;
    }
    
    // Get prefab data
    const auto& prefabData = m_prefab->GetRootData();
    
    // Restore instance from prefab data
    // This is a simplified version - full implementation would restore all properties
    m_instanceRoot->SetName(prefabData.name);
    m_instanceRoot->SetActive(prefabData.active);
    m_instanceRoot->SetLayer(prefabData.layer);
    m_instanceRoot->SetTag(prefabData.tag);
    
    // Restore Transform
    auto* transform = m_instanceRoot->GetTransform();
    if (transform) {
        transform->localPosition = prefabData.localPosition;
        transform->localRotation = prefabData.localRotation;
        transform->localScale = prefabData.localScale;
    }
    
    // TODO: Restore components and children
    
    return true;
}

bool PrefabConnection::IsPartOfInstance(GameObject* gameObject) const {
    if (!gameObject || !m_instanceRoot) {
        return false;
    }
    
    // Check if gameObject is the instance root or a descendant
    GameObject* current = gameObject;
    while (current) {
        if (current == m_instanceRoot) {
            return true;
        }
        current = current->GetParent();
    }
    
    return false;
}

bool PrefabConnection::CompareWithPrefab() const {
    if (!m_instanceRoot || !m_prefab) {
        return false;
    }
    
    const auto& prefabData = m_prefab->GetRootData();
    
    // Compare basic properties
    if (m_instanceRoot->GetName() != prefabData.name ||
        m_instanceRoot->IsActive() != prefabData.active ||
        m_instanceRoot->GetLayer() != prefabData.layer ||
        m_instanceRoot->GetTag() != prefabData.tag) {
        return true;  // Has overrides
    }
    
    // Compare Transform
    auto* transform = m_instanceRoot->GetTransform();
    if (transform) {
        if (transform->localPosition != prefabData.localPosition ||
            transform->localRotation != prefabData.localRotation ||
            transform->localScale != prefabData.localScale) {
            return true;  // Has overrides
        }
    }
    
    // TODO: Compare components and children
    
    return false;  // No overrides
}

void PrefabConnection::CollectOverrides() {
    // TODO: Collect all overrides from instance
    // This would be used for detailed override tracking
}

} // namespace Core
} // namespace Engine
