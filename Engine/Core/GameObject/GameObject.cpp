#include "GameObject.h"
#include "../Scene/Scene.h"
#include <algorithm>

namespace Engine {

GameObject::GameObject(ECS::World* world, Scene* scene)
    : m_world(world)
    , m_scene(scene)
    , m_entity(world->CreateEntity())
    , m_name("GameObject")
    , m_active(true)
    , m_layer(0)
    , m_tag("Untagged")
    , m_parent(nullptr)
    , m_started(false)
{
    // Create Transform component
    m_transform = m_world->AddComponent<Transform>(m_entity);
    m_transform->position = Math::Vector3d::zero;
    m_transform->localPosition = Math::Vector3d::zero;
    m_transform->rotation = Math::Quaterniond::identity;
    m_transform->localRotation = Math::Quaterniond::identity;
    m_transform->localScale = Math::Vector3d::one;
}

GameObject::~GameObject() {
    // Call OnDestroy on all components
    for (auto& pair : m_components) {
        if (pair.second) {
            pair.second->MarkForDestroy();
            pair.second->OnDestroy();
        }
    }
    m_components.clear();
    
    // Remove from parent
    if (m_parent) {
        m_parent->RemoveChild(this);
    }
    
    // Destroy children
    for (GameObject* child : m_children) {
        if (child) {
            delete child;
        }
    }
    m_children.clear();
    
    // Destroy ECS entity
    if (m_world) {
        m_world->DestroyEntity(m_entity);
    }
}

void GameObject::SetActive(bool active) {
    if (m_active == active) {
        return;
    }
    
    bool wasActiveInHierarchy = IsActiveInHierarchy();
    m_active = active;
    bool isActiveInHierarchy = IsActiveInHierarchy();
    
    // Call OnEnable/OnDisable on components if hierarchy state changed
    if (wasActiveInHierarchy != isActiveInHierarchy) {
        for (auto& pair : m_components) {
            if (pair.second && pair.second->IsEnabled()) {
                if (isActiveInHierarchy) {
                    pair.second->OnEnable();
                } else {
                    pair.second->OnDisable();
                }
            }
        }
    }
    
    // Update children active state
    for (GameObject* child : m_children) {
        if (child) {
            child->SetActive(active);
        }
    }
}

bool GameObject::IsActiveInHierarchy() const {
    if (!m_active) {
        return false;
    }
    
    if (m_parent) {
        return m_parent->IsActiveInHierarchy();
    }
    
    return true;
}

void GameObject::SetParent(GameObject* parent, bool worldPositionStays) {
    if (m_parent == parent) {
        return;
    }
    
    // Remove from old parent
    if (m_parent) {
        m_parent->RemoveChild(this);
    }
    
    // Set new parent
    m_parent = parent;
    
    if (m_parent) {
        m_parent->AddChild(this);
        
        // Update transform hierarchy
        if (m_transform && m_parent->GetTransform()) {
            m_transform->SetParent(m_parent->GetTransform(), worldPositionStays);
        }
    } else {
        // No parent
        if (m_transform) {
            m_transform->SetParent(nullptr, worldPositionStays);
        }
    }
}

GameObject* GameObject::GetChild(size_t index) const {
    if (index < m_children.size()) {
        return m_children[index];
    }
    return nullptr;
}

void GameObject::AddChild(GameObject* child) {
    if (child && std::find(m_children.begin(), m_children.end(), child) == m_children.end()) {
        m_children.push_back(child);
    }
}

void GameObject::RemoveChild(GameObject* child) {
    auto it = std::find(m_children.begin(), m_children.end(), child);
    if (it != m_children.end()) {
        m_children.erase(it);
    }
}

void GameObject::Start() {
    if (m_started) {
        return;
    }
    
    m_started = true;
    
    // Call Start on all components (only if enabled and GameObject is active)
    if (IsActiveInHierarchy()) {
        for (auto& pair : m_components) {
            if (pair.second && pair.second->IsEnabled()) {
                pair.second->Start();
            }
        }
    }
    
    // Start children
    for (GameObject* child : m_children) {
        if (child && child->IsActive()) {
            child->Start();
        }
    }
}

void GameObject::Update(double deltaTime) {
    if (!IsActiveInHierarchy()) {
        return;
    }
    
    // Update components
    for (auto& pair : m_components) {
        if (pair.second && pair.second->IsEnabled()) {
            pair.second->Update(deltaTime);
        }
    }
    
    // Update children
    for (GameObject* child : m_children) {
        if (child) {
            child->Update(deltaTime);
        }
    }
}

void GameObject::LateUpdate(double deltaTime) {
    if (!IsActiveInHierarchy()) {
        return;
    }
    
    // Late update components
    for (auto& pair : m_components) {
        if (pair.second && pair.second->IsEnabled()) {
            pair.second->LateUpdate(deltaTime);
        }
    }
    
    // Late update children
    for (GameObject* child : m_children) {
        if (child) {
            child->LateUpdate(deltaTime);
        }
    }
}

} // namespace Engine
