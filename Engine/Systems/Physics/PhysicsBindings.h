#pragma once

// C-style exported functions for P/Invoke from C#
// These functions wrap PhysicsQueries methods so they can be called from C#

#ifdef _WIN32
    #define ENGINE_API __declspec(dllexport)
#else
    #define ENGINE_API __attribute__((visibility("default")))
#endif

extern "C" {

// Forward declarations for C# types
struct Vector3 {
    float x, y, z;
};

struct RaycastHit {
    void* gameObject;  // GameObject* as void*
    Vector3 point;
    Vector3 normal;
    float distance;
};

// Physics query functions
ENGINE_API bool Physics_Raycast(Vector3* origin, Vector3* direction, RaycastHit* hit, float maxDistance);
ENGINE_API int Physics_RaycastAll(Vector3* origin, Vector3* direction, float maxDistance, RaycastHit* hitsBuffer, int maxHits);
ENGINE_API int Physics_OverlapSphere(Vector3* position, float radius, void** gameObjectsBuffer, int maxObjects);
ENGINE_API int Physics_OverlapBox(Vector3* center, Vector3* halfExtents, void** gameObjectsBuffer, int maxObjects);
ENGINE_API bool Physics_CheckSphere(Vector3* position, float radius);
ENGINE_API bool Physics_CheckBox(Vector3* center, Vector3* halfExtents);

// Collider functions
ENGINE_API bool Collider_GetIsTrigger(void* colliderPtr);
ENGINE_API void Collider_SetIsTrigger(void* colliderPtr, bool isTrigger);
ENGINE_API Vector3 Collider_GetCenter(void* colliderPtr);
ENGINE_API void Collider_SetCenter(void* colliderPtr, Vector3* center);
ENGINE_API void* Collider_GetAttachedRigidbody(void* colliderPtr);

// Rigidbody functions
ENGINE_API float Rigidbody_GetMass(void* rbPtr);
ENGINE_API void Rigidbody_SetMass(void* rbPtr, float mass);
ENGINE_API float Rigidbody_GetDrag(void* rbPtr);
ENGINE_API void Rigidbody_SetDrag(void* rbPtr, float drag);
ENGINE_API float Rigidbody_GetAngularDrag(void* rbPtr);
ENGINE_API void Rigidbody_SetAngularDrag(void* rbPtr, float angularDrag);
ENGINE_API bool Rigidbody_GetIsKinematic(void* rbPtr);
ENGINE_API void Rigidbody_SetIsKinematic(void* rbPtr, bool isKinematic);
ENGINE_API Vector3 Rigidbody_GetVelocity(void* rbPtr);
ENGINE_API void Rigidbody_SetVelocity(void* rbPtr, Vector3* velocity);
ENGINE_API Vector3 Rigidbody_GetAngularVelocity(void* rbPtr);
ENGINE_API void Rigidbody_SetAngularVelocity(void* rbPtr, Vector3* angularVelocity);
ENGINE_API void Rigidbody_AddForce(void* rbPtr, Vector3* force, int mode);
ENGINE_API void Rigidbody_AddTorque(void* rbPtr, Vector3* torque, int mode);

// GameObject helper
ENGINE_API void* GameObject_FromNativePtr(void* ptr);

// Collision data access functions (for C# P/Invoke)
ENGINE_API void* Collision_GetCollider(void* collisionPtr);
ENGINE_API void* Collision_GetRigidbody(void* collisionPtr);
ENGINE_API Vector3 Collision_GetRelativeVelocity(void* collisionPtr);
ENGINE_API int Collision_GetContactCount(void* collisionPtr);
ENGINE_API void Collision_GetContact(void* collisionPtr, int index, Vector3* point, Vector3* normal, float* separation);

// Physics event callbacks (called from C++ to C#)
// These functions dispatch events to C# PhysicsEventDispatcher
ENGINE_API void MonoBehaviour_OnCollisionEnter(void* gameObjectPtr, void* collisionPtr);
ENGINE_API void MonoBehaviour_OnCollisionStay(void* gameObjectPtr, void* collisionPtr);
ENGINE_API void MonoBehaviour_OnCollisionExit(void* gameObjectPtr, void* collisionPtr);
ENGINE_API void MonoBehaviour_OnTriggerEnter(void* gameObjectPtr, void* colliderPtr);
ENGINE_API void MonoBehaviour_OnTriggerStay(void* gameObjectPtr, void* colliderPtr);
ENGINE_API void MonoBehaviour_OnTriggerExit(void* gameObjectPtr, void* colliderPtr);

} // extern "C"
