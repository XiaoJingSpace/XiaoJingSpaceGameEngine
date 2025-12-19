#pragma once

#include "World.h"

namespace Engine {
namespace ECS {

class World;

/**
 * @brief Base class for ECS systems
 * 
 * Systems contain logic that operates on components.
 * They are updated every frame.
 */
class System {
public:
    virtual ~System() = default;

    // Called when system is registered to world
    virtual void OnRegister(World* world) {
        m_world = world;
    }

    // Called every frame
    virtual void Update(double deltaTime) {}

    // Called when system is removed from world
    virtual void OnUnregister() {
        m_world = nullptr;
    }

protected:
    World* m_world = nullptr;
};

} // namespace ECS
} // namespace Engine
