#pragma once

#include "Collider.h"
#include "PhysicsWorld.h"
#include <vector>
#include <memory>

namespace Engine {
namespace Systems {
namespace Physics {

// Forward declarations
class Collider;
struct Collision;

/**
 * @brief Physics event types
 */
enum class PhysicsEventType {
    CollisionEnter,
    CollisionStay,
    CollisionExit,
    TriggerEnter,
    TriggerStay,
    TriggerExit
};

/**
 * @brief Physics event data
 */
struct PhysicsEvent {
    PhysicsEventType type;
    Collider* colliderA;
    Collider* colliderB;
    Collision collision;
    bool isTrigger;
    
    PhysicsEvent(PhysicsEventType t, Collider* a, Collider* b, const Collision& col, bool trigger)
        : type(t), colliderA(a), colliderB(b), collision(col), isTrigger(trigger) {}
};

/**
 * @brief Physics Events System
 * 
 * Manages physics event queue and dispatches events to C# scripts.
 * Events are queued during physics step and dispatched at the end of the frame.
 */
class PhysicsEvents {
public:
    /**
     * @brief Get singleton instance
     */
    static PhysicsEvents& GetInstance();
    
    /**
     * @brief Queue a collision event
     */
    void QueueEvent(PhysicsEventType type, Collider* colliderA, Collider* colliderB, 
                   const Collision& collision, bool isTrigger);
    
    /**
     * @brief Process and dispatch all queued events
     * 
     * This should be called after physics step to dispatch events to C# scripts.
     */
    void DispatchEvents();
    
    /**
     * @brief Clear all queued events
     */
    void ClearEvents();
    
    /**
     * @brief Get number of queued events
     */
    size_t GetEventCount() const { return m_eventQueue.size(); }

private:
    PhysicsEvents() = default;
    ~PhysicsEvents() = default;
    
    // Non-copyable
    PhysicsEvents(const PhysicsEvents&) = delete;
    PhysicsEvents& operator=(const PhysicsEvents&) = delete;
    
    // Event queue
    std::vector<PhysicsEvent> m_eventQueue;
    
    // Dispatch event to C# scripts
    void DispatchEvent(const PhysicsEvent& event);
    
    // Helper to get GameObject from Collider
    class GameObject* GetGameObject(Collider* collider);
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
