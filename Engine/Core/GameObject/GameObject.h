#pragma once

#include "../ECS/World.h"
#include "../ECS/Types.h"
#include "../Transform/Transform.h"
#include "../Component/Component.h"
#include <string>
#include <vector>
#include <memory>
#include <typeindex>
#include <unordered_map>

namespace Engine {

class Scene;

/**
 * @brief GameObject class (Unity-style)
 * 
 * Represents a game object in the scene.
 * Wraps an ECS entity and provides Unity-style API.
 */
class GameObject {
public:
    GameObject(ECS::World* world, Scene* scene);
    ~GameObject();

    // Properties
    std::string GetName() const { return m_name; }
    void SetName(const std::string& name) { m_name = name; }

    bool IsActive() const { return m_active; }
    void SetActive(bool active);

    bool IsActiveInHierarchy() const;

    int GetLayer() const { return m_layer; }
    void SetLayer(int layer) { m_layer = layer; }

    std::string GetTag() const { return m_tag; }
    void SetTag(const std::string& tag) { m_tag = tag; }
    
    bool IsDontDestroyOnLoad() const { return m_dontDestroyOnLoad; }
    void SetDontDestroyOnLoad(bool dontDestroy) { m_dontDestroyOnLoad = dontDestroy; }

    // Transform
    Transform* GetTransform() const { return m_transform; }

    // Component management
    template<typename T>
    T* AddComponent() {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        
        // Check if component already exists
        auto* existing = GetComponent<T>();
        if (existing) {
            return existing;
        }

        // Create component
        T* component = new T();
        component->SetGameObject(this);
        
        // Store component
        std::type_index typeIndex = typeid(T);
        m_components[typeIndex] = std::unique_ptr<Component>(component);
        
        // Call Awake
        component->Awake();
        
        // Call OnEnable if GameObject is active in hierarchy
        if (IsActiveInHierarchy() && component->IsEnabled()) {
            component->OnEnable();
        }
        
        return component;
    }

    template<typename T>
    T* GetComponent() const {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        
        std::type_index typeIndex = typeid(T);
        auto it = m_components.find(typeIndex);
        if (it != m_components.end()) {
            return static_cast<T*>(it->second.get());
        }
        
        return nullptr;
    }

    template<typename T>
    bool HasComponent() const {
        return GetComponent<T>() != nullptr;
    }

    template<typename T>
    void RemoveComponent() {
        std::type_index typeIndex = typeid(T);
        auto it = m_components.find(typeIndex);
        if (it != m_components.end()) {
            it->second->MarkForDestroy();
            it->second->OnDestroy();
            m_components.erase(it);
        }
    }

    template<typename T>
    std::vector<T*> GetComponents() const {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        
        std::vector<T*> result;
        std::type_index typeIndex = typeid(T);
        
        // Check this GameObject
        auto it = m_components.find(typeIndex);
        if (it != m_components.end()) {
            result.push_back(static_cast<T*>(it->second.get()));
        }
        
        return result;
    }

    template<typename T>
    T* GetComponentInChildren() const {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        
        // Check this GameObject first
        T* component = GetComponent<T>();
        if (component) {
            return component;
        }
        
        // Check children recursively
        for (GameObject* child : m_children) {
            if (child) {
                component = child->GetComponentInChildren<T>();
                if (component) {
                    return component;
                }
            }
        }
        
        return nullptr;
    }

    template<typename T>
    std::vector<T*> GetComponentsInChildren() const {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        
        std::vector<T*> result;
        
        // Check this GameObject
        T* component = GetComponent<T>();
        if (component) {
            result.push_back(component);
        }
        
        // Check children recursively
        for (GameObject* child : m_children) {
            if (child) {
                std::vector<T*> childComponents = child->GetComponentsInChildren<T>();
                result.insert(result.end(), childComponents.begin(), childComponents.end());
            }
        }
        
        return result;
    }

    template<typename T>
    T* GetComponentInParent() const {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        
        if (m_parent) {
            T* component = m_parent->GetComponent<T>();
            if (component) {
                return component;
            }
            return m_parent->GetComponentInParent<T>();
        }
        
        return nullptr;
    }

    // Hierarchy
    GameObject* GetParent() const { return m_parent; }
    void SetParent(GameObject* parent, bool worldPositionStays = true);

    size_t GetChildCount() const { return m_children.size(); }
    GameObject* GetChild(size_t index) const;
    void AddChild(GameObject* child);
    void RemoveChild(GameObject* child);

    // ECS entity
    ECS::Entity GetEntity() const { return m_entity; }
    ECS::World* GetWorld() const { return m_world; }
    Scene* GetScene() const { return m_scene; }

    // Lifecycle
    void Start();
    void Update(double deltaTime);
    void LateUpdate(double deltaTime);

private:
    ECS::World* m_world;
    Scene* m_scene;
    ECS::Entity m_entity;
    
    std::string m_name;
    bool m_active;
    int m_layer;
    std::string m_tag;
    bool m_dontDestroyOnLoad = false; // DontDestroyOnLoad flag
    
    Transform* m_transform;
    
    std::unordered_map<std::type_index, std::unique_ptr<Component>> m_components;
    
    GameObject* m_parent;
    std::vector<GameObject*> m_children;
    
    bool m_started;
};

} // namespace Engine
