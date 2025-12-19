#pragma once

#include "Types.h"
#include "Component.h"
#include "System.h"
#include <unordered_map>
#include <vector>
#include <memory>
#include <typeindex>
#include <cstdint>
#include <bitset>

namespace Engine {
namespace ECS {

class World {
public:
    World();
    ~World();

    // Entity management
    Entity CreateEntity();
    void DestroyEntity(Entity entity);
    bool IsValid(Entity entity) const;

    // Component management
    template<typename T>
    T* AddComponent(Entity entity, const T& component = T()) {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        ComponentTypeId typeId = GetComponentTypeId<T>();
        
        auto& componentMap = m_components[typeId];
        componentMap[entity] = std::make_unique<T>(component);
        
        // Update entity component mask cache (if exists)
        auto maskIt = m_entityMasks.find(entity);
        if (maskIt != m_entityMasks.end()) {
            maskIt->second.set(typeId);
        }
        
        return static_cast<T*>(componentMap[entity].get());
    }

    template<typename T>
    T* GetComponent(Entity entity) {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        ComponentTypeId typeId = GetComponentTypeId<T>();
        
        auto it = m_components.find(typeId);
        if (it == m_components.end()) {
            return nullptr;
        }
        
        auto componentIt = it->second.find(entity);
        if (componentIt == it->second.end()) {
            return nullptr;
        }
        
        return static_cast<T*>(componentIt->second.get());
    }

    template<typename T>
    bool HasComponent(Entity entity) const {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        ComponentTypeId typeId = GetComponentTypeId<T>();
        
        auto it = m_components.find(typeId);
        if (it == m_components.end()) {
            return false;
        }
        
        return it->second.find(entity) != it->second.end();
    }

    template<typename T>
    void RemoveComponent(Entity entity) {
        static_assert(std::is_base_of_v<Component, T>, "T must inherit from Component");
        ComponentTypeId typeId = GetComponentTypeId<T>();
        
        auto it = m_components.find(typeId);
        if (it != m_components.end()) {
            it->second.erase(entity);
        }
        
        // Update entity component mask cache (if exists)
        auto maskIt = m_entityMasks.find(entity);
        if (maskIt != m_entityMasks.end()) {
            maskIt->second.reset(typeId);
        }
    }

    // System management
    void RegisterSystem(std::shared_ptr<System> system);
    void UnregisterSystem(System* system);
    void UpdateSystems(double deltaTime);

    // Query entities with specific components (optimized with component mask)
    template<typename... Components>
    std::vector<Entity> QueryEntities() {
        std::vector<Entity> result;
        
        // Build component mask for query
        ComponentMask queryMask = GetComponentMask<Components...>();
        
        // Get all entities that have all required components
        for (Entity entity : m_entities) {
            ComponentMask entityMask = GetEntityComponentMask(entity);
            
            // Check if entity has all required components using bitwise AND
            if ((entityMask & queryMask) == queryMask) {
                result.push_back(entity);
            }
        }
        
        return result;
    }

    // Get component mask for an entity (with caching)
    ComponentMask GetEntityComponentMask(Entity entity) const {
        auto it = m_entityMasks.find(entity);
        if (it != m_entityMasks.end()) {
            return it->second;
        }
        
        // Build mask on demand
        ComponentMask mask;
        for (const auto& componentPair : m_components) {
            if (componentPair.second.find(entity) != componentPair.second.end()) {
                mask.set(componentPair.first);
            }
        }
        
        // Cache the mask
        m_entityMasks[entity] = mask;
        return mask;
    }

    // Get all entities
    const std::vector<Entity>& GetAllEntities() const {
        return m_entities;
    }

private:
    // Entity management
    std::vector<Entity> m_entities;
    Entity m_nextEntityId;
    
    // Component storage: ComponentTypeId -> (Entity -> Component)
    std::unordered_map<ComponentTypeId, std::unordered_map<Entity, std::unique_ptr<Component>>> m_components;
    
    // Component mask cache for entities (for fast queries)
    mutable std::unordered_map<Entity, ComponentMask> m_entityMasks;
    
    // Systems
    std::vector<std::shared_ptr<System>> m_systems;
    
    // Get all systems (for external access)
    const std::vector<std::shared_ptr<System>>& GetAllSystems() const { return m_systems; }
};

} // namespace ECS
} // namespace Engine
