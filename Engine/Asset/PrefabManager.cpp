#include "PrefabManager.h"
#include "PrefabAsset.h"
#include "../Core/GameObject/GameObject.h"
#include "../Core/Prefab/PrefabConnection.h"
#include "../Core/Scene/Scene.h"
#include "../Core/Serialization/SerializationFormat.h"

namespace Engine {
namespace Asset {

PrefabManager& PrefabManager::GetInstance() {
    static PrefabManager instance;
    return instance;
}

std::shared_ptr<PrefabAsset> PrefabManager::LoadPrefab(const std::string& path) {
    // Check cache
    auto it = m_prefabsByPath.find(path);
    if (it != m_prefabsByPath.end()) {
        return GetPrefab(it->second);
    }
    
    // Load prefab
    auto prefab = std::make_shared<PrefabAsset>();
    if (!prefab->LoadFromFile(path)) {
        return nullptr;
    }
    
    // Register prefab
    RegisterPrefab(prefab);
    
    return prefab;
}

std::shared_ptr<PrefabAsset> PrefabManager::GetPrefab(const Utils::GUID& guid) const {
    auto it = m_prefabs.find(guid);
    if (it != m_prefabs.end()) {
        return it->second;
    }
    return nullptr;
}

std::shared_ptr<PrefabAsset> PrefabManager::GetPrefabByPath(const std::string& path) const {
    auto it = m_prefabsByPath.find(path);
    if (it != m_prefabsByPath.end()) {
        return GetPrefab(it->second);
    }
    return nullptr;
}

void PrefabManager::RegisterPrefab(std::shared_ptr<PrefabAsset> prefab) {
    if (!prefab) return;
    
    m_prefabs[prefab->GetGUID()] = prefab;
    if (!prefab->GetPath().empty()) {
        m_prefabsByPath[prefab->GetPath()] = prefab->GetGUID();
    }
}

void PrefabManager::UnregisterPrefab(const Utils::GUID& guid) {
    auto it = m_prefabs.find(guid);
    if (it != m_prefabs.end()) {
        auto prefab = it->second;
        if (!prefab->GetPath().empty()) {
            m_prefabsByPath.erase(prefab->GetPath());
        }
        m_prefabs.erase(it);
    }
}

std::shared_ptr<PrefabAsset> PrefabManager::CreatePrefab(Core::GameObject* root, const std::string& path) {
    if (!root) {
        return nullptr;
    }
    
    auto prefab = PrefabAsset::CreateFromGameObject(root);
    if (!prefab) {
        return nullptr;
    }
    
    // Save to file
    if (!path.empty()) {
        // Determine format from extension
        std::string ext = path.substr(path.find_last_of('.') + 1);
        Serialization::SerializationFormat format = (ext == "bin" || ext == "binary")
            ? Serialization::SerializationFormat::Binary
            : Serialization::SerializationFormat::JSON;
        
        if (!prefab->SaveToFile(path, format)) {
            return nullptr;
        }
    }
    
    RegisterPrefab(prefab);
    return prefab;
}

Core::GameObject* PrefabManager::InstantiatePrefab(std::shared_ptr<PrefabAsset> prefab,
                                                   Core::Scene* scene,
                                                   Core::GameObject* parent) {
    if (!prefab || !scene) {
        return nullptr;
    }
    
    Core::GameObject* instance = prefab->Instantiate(scene, parent);
    if (instance) {
        RegisterInstance(instance, prefab);
    }
    
    return instance;
}

Core::GameObject* PrefabManager::InstantiatePrefab(std::shared_ptr<PrefabAsset> prefab,
                                                   Core::Scene* scene,
                                                   const Math::Vector3d& position,
                                                   const Math::Quaterniond& rotation,
                                                   Core::GameObject* parent) {
    if (!prefab || !scene) {
        return nullptr;
    }
    
    Core::GameObject* instance = prefab->Instantiate(scene, position, rotation, parent);
    if (instance) {
        RegisterInstance(instance, prefab);
    }
    
    return instance;
}

void PrefabManager::RegisterInstance(Core::GameObject* instance, std::shared_ptr<PrefabAsset> prefab) {
    if (!instance || !prefab) {
        return;
    }
    
    auto connection = Core::PrefabConnection::Create(instance, prefab);
    if (connection) {
        m_instances[instance] = std::move(connection);
    }
}

Core::PrefabConnection* PrefabManager::GetConnection(Core::GameObject* instance) const {
    auto it = m_instances.find(instance);
    if (it != m_instances.end()) {
        return it->second.get();
    }
    return nullptr;
}

void PrefabManager::UnregisterInstance(Core::GameObject* instance) {
    m_instances.erase(instance);
}

bool PrefabManager::IsPrefabInstance(Core::GameObject* gameObject) const {
    if (!gameObject) return false;
    
    // Check if gameObject or any of its parents is a registered instance
    Core::GameObject* current = gameObject;
    while (current) {
        if (m_instances.find(current) != m_instances.end()) {
            return true;
        }
        current = current->GetParent();
    }
    
    return false;
}

void PrefabManager::Clear() {
    m_prefabs.clear();
    m_prefabsByPath.clear();
    m_instances.clear();
}

} // namespace Asset
} // namespace Engine
