#include "World.h"
#include <algorithm>

namespace Engine {
namespace ECS {

World::World() : m_nextEntityId(1) {
}

World::~World() {
    // Clean up all systems
    for (auto& system : m_systems) {
        if (system) {
            system->OnUnregister();
        }
    }
    m_systems.clear();
    
    // Clear all components
    m_components.clear();
    m_entities.clear();
    m_entityMasks.clear();
}

Entity World::CreateEntity() {
    Entity entity = m_nextEntityId++;
    m_entities.push_back(entity);
    return entity;
}

void World::DestroyEntity(Entity entity) {
    // Remove all components for this entity
    for (auto& componentMap : m_components) {
        componentMap.second.erase(entity);
    }
    
    // Remove entity mask cache
    auto maskIt = m_entityMasks.find(entity);
    if (maskIt != m_entityMasks.end()) {
        m_entityMasks.erase(maskIt);
    }
    
    // Remove entity from list
    m_entities.erase(
        std::remove(m_entities.begin(), m_entities.end(), entity),
        m_entities.end()
    );
}

bool World::IsValid(Entity entity) const {
    return std::find(m_entities.begin(), m_entities.end(), entity) != m_entities.end();
}

void World::RegisterSystem(std::shared_ptr<System> system) {
    if (system) {
        system->OnRegister(this);
        m_systems.push_back(system);
    }
}

void World::UnregisterSystem(System* system) {
    auto it = std::find_if(m_systems.begin(), m_systems.end(),
        [system](const std::shared_ptr<System>& s) {
            return s.get() == system;
        });
    
    if (it != m_systems.end()) {
        (*it)->OnUnregister();
        m_systems.erase(it);
    }
}

void World::UpdateSystems(double deltaTime) {
    for (auto& system : m_systems) {
        if (system) {
            system->Update(deltaTime);
        }
    }
}

} // namespace ECS
} // namespace Engine
