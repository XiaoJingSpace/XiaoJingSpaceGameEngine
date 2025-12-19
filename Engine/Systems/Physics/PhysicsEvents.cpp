#include "PhysicsEvents.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Scripting/MonoRuntime.h"
#include "../../Scripting/DotNetRuntime.h"
#include "../../Scripting/DotNetHosting.h"
#include "../../Core/Log.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace Physics {

PhysicsEvents& PhysicsEvents::GetInstance() {
    static PhysicsEvents instance;
    return instance;
}

void PhysicsEvents::QueueEvent(PhysicsEventType type, Collider* colliderA, Collider* colliderB,
                               const Collision& collision, bool isTrigger) {
    if (!colliderA || !colliderB) {
        return;
    }
    
    m_eventQueue.emplace_back(type, colliderA, colliderB, collision, isTrigger);
}

void PhysicsEvents::DispatchEvents() {
    if (m_eventQueue.empty()) {
        return;
    }
    
    // Process all events
    for (const auto& event : m_eventQueue) {
        DispatchEvent(event);
    }
    
    // Clear queue after dispatching
    m_eventQueue.clear();
}

void PhysicsEvents::ClearEvents() {
    m_eventQueue.clear();
}

void PhysicsEvents::DispatchEvent(const PhysicsEvent& event) {
    if (!event.colliderA || !event.colliderB) {
        return;
    }
    
    GameObject* gameObjectA = GetGameObject(event.colliderA);
    if (!gameObjectA) {
        return;
    }
    
    // Call C# MonoBehaviour physics event methods via MonoRuntime or DotNetRuntime
    std::string methodName;
    
    switch (event.type) {
        case PhysicsEventType::CollisionEnter:
            methodName = "OnCollisionEnter";
            break;
        case PhysicsEventType::CollisionStay:
            methodName = "OnCollisionStay";
            break;
        case PhysicsEventType::CollisionExit:
            methodName = "OnCollisionExit";
            break;
        case PhysicsEventType::TriggerEnter:
            methodName = "OnTriggerEnter";
            break;
        case PhysicsEventType::TriggerStay:
            methodName = "OnTriggerStay";
            break;
        case PhysicsEventType::TriggerExit:
            methodName = "OnTriggerExit";
            break;
    }
    
    // Prepare collision/collider pointer
    void* collisionPtr = nullptr;
    if (event.isTrigger) {
        collisionPtr = event.colliderB;
    } else {
        // Pass collision data pointer (C++ Collision struct)
        collisionPtr = const_cast<Collision*>(&event.collision);
    }
    
    // Determine event type: 0=Enter, 1=Stay, 2=Exit
    int eventType = 0;
    switch (event.type) {
        case PhysicsEventType::CollisionEnter:
        case PhysicsEventType::TriggerEnter:
            eventType = 0;
            break;
        case PhysicsEventType::CollisionStay:
        case PhysicsEventType::TriggerStay:
            eventType = 1;
            break;
        case PhysicsEventType::CollisionExit:
        case PhysicsEventType::TriggerExit:
            eventType = 2;
            break;
    }
    
    // Try MonoRuntime first
    if (Scripting::MonoRuntime::IsInitialized()) {
        // Prepare arguments: GameObject pointer and collision/collider pointer
        void* args[2];
        args[0] = gameObjectA;
        args[1] = collisionPtr;
        
        // Call MonoBehaviour physics event dispatcher
        // This will iterate through all MonoBehaviour components on the GameObject
        // and call the appropriate method if it exists
        Scripting::MonoRuntime::CallStaticMethod("Engine", "PhysicsEventDispatcher", methodName, args);
    } 
    // Fallback to DotNetRuntime
    else if (Scripting::DotNetRuntime::IsInitialized() || Scripting::DotNetHosting::IsInitialized()) {
        // Use DotNetHosting to dispatch physics event
        if (Scripting::DotNetHosting::IsInitialized()) {
            Scripting::DotNetHosting::DispatchPhysicsEvent(gameObjectA, collisionPtr, event.isTrigger, eventType);
        } else {
            Core::Log::DebugFmt("PhysicsEvents::DispatchEvent: DotNetRuntime initialized but DotNetHosting not available", 
                               methodName.c_str());
        }
    } else {
        Core::Log::WarningFmt("PhysicsEvents::DispatchEvent: No scripting runtime initialized, event %s not dispatched", 
                             methodName.c_str());
    }
}

GameObject* PhysicsEvents::GetGameObject(Collider* collider) {
    if (!collider) {
        return nullptr;
    }
    
    return collider->GetGameObject();
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
