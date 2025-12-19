#include "PhysicsBindings.h"
#include "PhysicsQueries.h"
#include "PhysicsWorld.h"
#include "Collider.h"
#include "Rigidbody.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Scripting/DotNetHosting.h"
#include <vector>
#include <algorithm>

extern "C" {

// Helper to convert Vector3d to C# Vector3
static Vector3 ToCSVector3(const Engine::Math::Vector3d& vec) {
    Vector3 result;
    result.x = static_cast<float>(vec.x);
    result.y = static_cast<float>(vec.y);
    result.z = static_cast<float>(vec.z);
    return result;
}

// Helper to convert C# Vector3 to Vector3d
static Engine::Math::Vector3d FromCSVector3(const Vector3* vec) {
    return Engine::Math::Vector3d(
        static_cast<double>(vec->x),
        static_cast<double>(vec->y),
        static_cast<double>(vec->z)
    );
}

// Helper to convert RaycastHit to C# RaycastHit
static void ToCSRaycastHit(const Engine::Systems::Physics::RaycastHit& hit, RaycastHit* csHit) {
    csHit->gameObject = hit.gameObject;
    csHit->point = ToCSVector3(hit.point);
    csHit->normal = ToCSVector3(hit.normal);
    csHit->distance = static_cast<float>(hit.distance);
}

bool Physics_Raycast(Vector3* origin, Vector3* direction, RaycastHit* hit, float maxDistance) {
    if (!origin || !direction || !hit) {
        return false;
    }
    
    Engine::Math::Vector3d originVec = FromCSVector3(origin);
    Engine::Math::Vector3d directionVec = FromCSVector3(direction);
    
    Engine::Systems::Physics::RaycastHit cppHit;
    bool result = Engine::Systems::Physics::PhysicsQueries::Raycast(
        originVec, directionVec, cppHit, static_cast<double>(maxDistance)
    );
    
    if (result) {
        ToCSRaycastHit(cppHit, hit);
    }
    
    return result;
}

int Physics_RaycastAll(Vector3* origin, Vector3* direction, float maxDistance, 
                      RaycastHit* hitsBuffer, int maxHits) {
    if (!origin || !direction || !hitsBuffer || maxHits <= 0) {
        return 0;
    }
    
    Engine::Math::Vector3d originVec = FromCSVector3(origin);
    Engine::Math::Vector3d directionVec = FromCSVector3(direction);
    
    std::vector<Engine::Systems::Physics::RaycastHit> cppHits = 
        Engine::Systems::Physics::PhysicsQueries::RaycastAll(
            originVec, directionVec, static_cast<double>(maxDistance)
        );
    
    int hitCount = static_cast<int>(cppHits.size());
    if (hitCount > maxHits) {
        hitCount = maxHits;
    }
    
    for (int i = 0; i < hitCount; ++i) {
        ToCSRaycastHit(cppHits[i], &hitsBuffer[i]);
    }
    
    return hitCount;
}

int Physics_OverlapSphere(Vector3* position, float radius, void** gameObjectsBuffer, int maxObjects) {
    if (!position || !gameObjectsBuffer || maxObjects <= 0) {
        return 0;
    }
    
    Engine::Math::Vector3d posVec = FromCSVector3(position);
    std::vector<Engine::Core::GameObject*> gameObjects = 
        Engine::Systems::Physics::PhysicsQueries::OverlapSphere(posVec, static_cast<double>(radius));
    
    int count = static_cast<int>(gameObjects.size());
    if (count > maxObjects) {
        count = maxObjects;
    }
    
    for (int i = 0; i < count; ++i) {
        gameObjectsBuffer[i] = gameObjects[i];
    }
    
    return count;
}

int Physics_OverlapBox(Vector3* center, Vector3* halfExtents, void** gameObjectsBuffer, int maxObjects) {
    if (!center || !halfExtents || !gameObjectsBuffer || maxObjects <= 0) {
        return 0;
    }
    
    Engine::Math::Vector3d centerVec = FromCSVector3(center);
    Engine::Math::Vector3d halfExtentsVec = FromCSVector3(halfExtents);
    
    std::vector<Engine::Core::GameObject*> gameObjects = 
        Engine::Systems::Physics::PhysicsQueries::OverlapBox(centerVec, halfExtentsVec);
    
    int count = static_cast<int>(gameObjects.size());
    if (count > maxObjects) {
        count = maxObjects;
    }
    
    for (int i = 0; i < count; ++i) {
        gameObjectsBuffer[i] = gameObjects[i];
    }
    
    return count;
}

bool Physics_CheckSphere(Vector3* position, float radius) {
    if (!position) {
        return false;
    }
    
    Engine::Math::Vector3d posVec = FromCSVector3(position);
    return Engine::Systems::Physics::PhysicsQueries::CheckSphere(posVec, static_cast<double>(radius));
}

bool Physics_CheckBox(Vector3* center, Vector3* halfExtents) {
    if (!center || !halfExtents) {
        return false;
    }
    
    Engine::Math::Vector3d centerVec = FromCSVector3(center);
    Engine::Math::Vector3d halfExtentsVec = FromCSVector3(halfExtents);
    return Engine::Systems::Physics::PhysicsQueries::CheckBox(centerVec, halfExtentsVec);
}

// Collider functions
bool Collider_GetIsTrigger(void* colliderPtr) {
    if (!colliderPtr) {
        return false;
    }
    Engine::Systems::Physics::Collider* collider = static_cast<Engine::Systems::Physics::Collider*>(colliderPtr);
    return collider->GetIsTrigger();
}

void Collider_SetIsTrigger(void* colliderPtr, bool isTrigger) {
    if (!colliderPtr) {
        return;
    }
    Engine::Systems::Physics::Collider* collider = static_cast<Engine::Systems::Physics::Collider*>(colliderPtr);
    collider->SetIsTrigger(isTrigger);
}

Vector3 Collider_GetCenter(void* colliderPtr) {
    Vector3 result = {0, 0, 0};
    if (!colliderPtr) {
        return result;
    }
    Engine::Systems::Physics::Collider* collider = static_cast<Engine::Systems::Physics::Collider*>(colliderPtr);
    Engine::Math::Vector3d center = collider->GetCenter();
    return ToCSVector3(center);
}

void Collider_SetCenter(void* colliderPtr, Vector3* center) {
    if (!colliderPtr || !center) {
        return;
    }
    Engine::Systems::Physics::Collider* collider = static_cast<Engine::Systems::Physics::Collider*>(colliderPtr);
    Engine::Math::Vector3d centerVec = FromCSVector3(center);
    collider->SetCenter(centerVec);
}

void* Collider_GetAttachedRigidbody(void* colliderPtr) {
    if (!colliderPtr) {
        return nullptr;
    }
    Engine::Systems::Physics::Collider* collider = static_cast<Engine::Systems::Physics::Collider*>(colliderPtr);
    Engine::Systems::Physics::Rigidbody* rb = collider->GetAttachedRigidbody();
    return rb;
}

// Rigidbody functions
float Rigidbody_GetMass(void* rbPtr) {
    if (!rbPtr) {
        return 1.0f;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    return static_cast<float>(rb->GetMass());
}

void Rigidbody_SetMass(void* rbPtr, float mass) {
    if (!rbPtr) {
        return;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    rb->SetMass(static_cast<double>(mass));
}

float Rigidbody_GetDrag(void* rbPtr) {
    if (!rbPtr) {
        return 0.0f;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    return static_cast<float>(rb->GetDrag());
}

void Rigidbody_SetDrag(void* rbPtr, float drag) {
    if (!rbPtr) {
        return;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    rb->SetDrag(static_cast<double>(drag));
}

float Rigidbody_GetAngularDrag(void* rbPtr) {
    if (!rbPtr) {
        return 0.05f;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    return static_cast<float>(rb->GetAngularDrag());
}

void Rigidbody_SetAngularDrag(void* rbPtr, float angularDrag) {
    if (!rbPtr) {
        return;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    rb->SetAngularDrag(static_cast<double>(angularDrag));
}

bool Rigidbody_GetIsKinematic(void* rbPtr) {
    if (!rbPtr) {
        return false;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    return rb->GetIsKinematic();
}

void Rigidbody_SetIsKinematic(void* rbPtr, bool isKinematic) {
    if (!rbPtr) {
        return;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    rb->SetIsKinematic(isKinematic);
}

Vector3 Rigidbody_GetVelocity(void* rbPtr) {
    Vector3 result = {0, 0, 0};
    if (!rbPtr) {
        return result;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    Engine::Math::Vector3d velocity = rb->GetVelocity();
    return ToCSVector3(velocity);
}

void Rigidbody_SetVelocity(void* rbPtr, Vector3* velocity) {
    if (!rbPtr || !velocity) {
        return;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    Engine::Math::Vector3d velVec = FromCSVector3(velocity);
    rb->SetVelocity(velVec);
}

Vector3 Rigidbody_GetAngularVelocity(void* rbPtr) {
    Vector3 result = {0, 0, 0};
    if (!rbPtr) {
        return result;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    Engine::Math::Vector3d angularVel = rb->GetAngularVelocity();
    return ToCSVector3(angularVel);
}

void Rigidbody_SetAngularVelocity(void* rbPtr, Vector3* angularVelocity) {
    if (!rbPtr || !angularVelocity) {
        return;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    Engine::Math::Vector3d angVelVec = FromCSVector3(angularVelocity);
    rb->SetAngularVelocity(angVelVec);
}

void Rigidbody_AddForce(void* rbPtr, Vector3* force, int mode) {
    if (!rbPtr || !force) {
        return;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    Engine::Math::Vector3d forceVec = FromCSVector3(force);
    Engine::Systems::Physics::ForceMode forceMode = static_cast<Engine::Systems::Physics::ForceMode>(mode);
    rb->AddForce(forceVec, forceMode);
}

void Rigidbody_AddTorque(void* rbPtr, Vector3* torque, int mode) {
    if (!rbPtr || !torque) {
        return;
    }
    Engine::Systems::Physics::Rigidbody* rb = static_cast<Engine::Systems::Physics::Rigidbody*>(rbPtr);
    Engine::Math::Vector3d torqueVec = FromCSVector3(torque);
    Engine::Systems::Physics::ForceMode forceMode = static_cast<Engine::Systems::Physics::ForceMode>(mode);
    rb->AddTorque(torqueVec, forceMode);
}

// GameObject helper - simple passthrough for now
void* GameObject_FromNativePtr(void* ptr) {
    return ptr;
}

// Collision data access functions (for C# P/Invoke)
ENGINE_API void* Collision_GetCollider(void* collisionPtr) {
    if (!collisionPtr) {
        return nullptr;
    }
    Engine::Systems::Physics::Collision* collision = static_cast<Engine::Systems::Physics::Collision*>(collisionPtr);
    return collision->collider;
}

ENGINE_API void* Collision_GetRigidbody(void* collisionPtr) {
    if (!collisionPtr) {
        return nullptr;
    }
    Engine::Systems::Physics::Collision* collision = static_cast<Engine::Systems::Physics::Collision*>(collisionPtr);
    return collision->rigidbody;
}

ENGINE_API Vector3 Collision_GetRelativeVelocity(void* collisionPtr) {
    Vector3 result = {0, 0, 0};
    if (!collisionPtr) {
        return result;
    }
    Engine::Systems::Physics::Collision* collision = static_cast<Engine::Systems::Physics::Collision*>(collisionPtr);
    return ToCSVector3(collision->relativeVelocity);
}

ENGINE_API int Collision_GetContactCount(void* collisionPtr) {
    if (!collisionPtr) {
        return 0;
    }
    Engine::Systems::Physics::Collision* collision = static_cast<Engine::Systems::Physics::Collision*>(collisionPtr);
    return collision->contactCount;
}

ENGINE_API void Collision_GetContact(void* collisionPtr, int index, Vector3* point, Vector3* normal, float* separation) {
    if (!collisionPtr || !point || !normal || !separation || index < 0) {
        return;
    }
    Engine::Systems::Physics::Collision* collision = static_cast<Engine::Systems::Physics::Collision*>(collisionPtr);
    if (index >= collision->contactCount || index >= 8) {
        return;
    }
    
    const auto& contact = collision->contacts[index];
    *point = ToCSVector3(contact.point);
    *normal = ToCSVector3(contact.normal);
    *separation = static_cast<float>(contact.separation);
}

// Physics event callbacks - these call C# PhysicsEventDispatcher
// The actual MonoBehaviour method invocation happens in C# PhysicsEventDispatcher

void MonoBehaviour_OnCollisionEnter(void* gameObjectPtr, void* collisionPtr) {
    // Call C# PhysicsEventDispatcher via DotNetHosting
    if (Engine::Scripting::DotNetHosting::IsInitialized()) {
        Engine::Scripting::DotNetHosting::DispatchPhysicsEvent(gameObjectPtr, collisionPtr, false, 0);
    }
}

void MonoBehaviour_OnCollisionStay(void* gameObjectPtr, void* collisionPtr) {
    if (Engine::Scripting::DotNetHosting::IsInitialized()) {
        Engine::Scripting::DotNetHosting::DispatchPhysicsEvent(gameObjectPtr, collisionPtr, false, 1);
    }
}

void MonoBehaviour_OnCollisionExit(void* gameObjectPtr, void* collisionPtr) {
    if (Engine::Scripting::DotNetHosting::IsInitialized()) {
        Engine::Scripting::DotNetHosting::DispatchPhysicsEvent(gameObjectPtr, collisionPtr, false, 2);
    }
}

void MonoBehaviour_OnTriggerEnter(void* gameObjectPtr, void* colliderPtr) {
    if (Engine::Scripting::DotNetHosting::IsInitialized()) {
        Engine::Scripting::DotNetHosting::DispatchPhysicsEvent(gameObjectPtr, colliderPtr, true, 0);
    }
}

void MonoBehaviour_OnTriggerStay(void* gameObjectPtr, void* colliderPtr) {
    if (Engine::Scripting::DotNetHosting::IsInitialized()) {
        Engine::Scripting::DotNetHosting::DispatchPhysicsEvent(gameObjectPtr, colliderPtr, true, 1);
    }
}

void MonoBehaviour_OnTriggerExit(void* gameObjectPtr, void* colliderPtr) {
    if (Engine::Scripting::DotNetHosting::IsInitialized()) {
        Engine::Scripting::DotNetHosting::DispatchPhysicsEvent(gameObjectPtr, colliderPtr, true, 2);
    }
}

} // extern "C"
