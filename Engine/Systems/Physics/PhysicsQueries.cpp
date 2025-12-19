#include "PhysicsQueries.h"
#include "PhysicsWorld.h"
#include "Collider.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include <btBulletDynamicsCommon.h>
#include <algorithm>
#include <cmath>
#include <set>

namespace Engine {
namespace Systems {
namespace Physics {

// Helper function to get GameObject from Bullet collision object
static Core::GameObject* GetGameObjectFromCollisionObject(const btCollisionObject* obj) {
    if (!obj) {
        return nullptr;
    }
    
    // The user pointer should be set to Collider* when creating the collision object
    void* userPtr = obj->getUserPointer();
    if (userPtr) {
        Collider* collider = static_cast<Collider*>(userPtr);
        if (collider) {
            return collider->GetGameObject();
        }
    }
    
    return nullptr;
}

bool PhysicsQueries::Raycast(const Math::Vector3d& origin,
                             const Math::Vector3d& direction,
                             RaycastHit& hit,
                             double maxDistance) {
#ifdef BULLET_PHYSICS_AVAILABLE
    auto& physicsWorld = PhysicsWorld::GetInstance();
    if (!physicsWorld.IsInitialized()) {
        return false;
    }
    
    auto* dynamicsWorld = physicsWorld.GetDynamicsWorld();
    if (!dynamicsWorld) {
        return false;
    }
    
    // Normalize direction
    Math::Vector3d normalizedDir = direction.normalized();
    
    // Calculate ray end point
    Math::Vector3d rayEnd = origin + normalizedDir * maxDistance;
    
    // Convert to Bullet types
    btVector3 rayFrom = BulletUtils::ToBullet(origin);
    btVector3 rayTo = BulletUtils::ToBullet(rayEnd);
    
    // Perform raycast
    btCollisionWorld::ClosestRayResultCallback callback(rayFrom, rayTo);
    dynamicsWorld->rayTest(rayFrom, rayTo, callback);
    
    if (callback.hasHit()) {
        hit.point = BulletUtils::FromBullet(callback.m_hitPointWorld);
        hit.normal = BulletUtils::FromBullet(callback.m_hitNormalWorld);
        hit.distance = callback.m_closestHitFraction * maxDistance;
        hit.gameObject = GetGameObjectFromCollisionObject(callback.m_collisionObject);
        return true;
    }
#endif
    
    return false;
}

std::vector<RaycastHit> PhysicsQueries::RaycastAll(const Math::Vector3d& origin,
                                                    const Math::Vector3d& direction,
                                                    double maxDistance) {
    std::vector<RaycastHit> hits;
    
#ifdef BULLET_PHYSICS_AVAILABLE
    auto& physicsWorld = PhysicsWorld::GetInstance();
    if (!physicsWorld.IsInitialized()) {
        return hits;
    }
    
    auto* dynamicsWorld = physicsWorld.GetDynamicsWorld();
    if (!dynamicsWorld) {
        return hits;
    }
    
    // Normalize direction
    Math::Vector3d normalizedDir = direction.normalized();
    
    // Calculate ray end point
    Math::Vector3d rayEnd = origin + normalizedDir * maxDistance;
    
    // Convert to Bullet types
    btVector3 rayFrom = BulletUtils::ToBullet(origin);
    btVector3 rayTo = BulletUtils::ToBullet(rayEnd);
    
    // Perform raycast (all hits)
    btCollisionWorld::AllHitsRayResultCallback callback(rayFrom, rayTo);
    dynamicsWorld->rayTest(rayFrom, rayTo, callback);
    
    hits.reserve(callback.m_hitPointWorld.size());
    
    for (int i = 0; i < callback.m_hitPointWorld.size(); ++i) {
        RaycastHit hit;
        hit.point = BulletUtils::FromBullet(callback.m_hitPointWorld[i]);
        hit.normal = BulletUtils::FromBullet(callback.m_hitNormalWorld[i]);
        hit.distance = callback.m_closestHitFraction[i] * maxDistance;
        hit.gameObject = GetGameObjectFromCollisionObject(callback.m_collisionObjects[i]);
        hits.push_back(hit);
    }
    
    // Sort by distance (closest first)
    std::sort(hits.begin(), hits.end(), [](const RaycastHit& a, const RaycastHit& b) {
        return a.distance < b.distance;
    });
#endif
    
    return hits;
}

std::vector<Core::GameObject*> PhysicsQueries::OverlapSphere(const Math::Vector3d& position,
                                                             double radius) {
    std::vector<Core::GameObject*> results;
    
#ifdef BULLET_PHYSICS_AVAILABLE
    auto& physicsWorld = PhysicsWorld::GetInstance();
    if (!physicsWorld.IsInitialized()) {
        return results;
    }
    
    auto* dynamicsWorld = physicsWorld.GetDynamicsWorld();
    if (!dynamicsWorld) {
        return results;
    }
    
    // Validate input
    if (radius <= 0.0) {
        return results;
    }
    
    // Create sphere shape
    btSphereShape sphere(static_cast<btScalar>(radius));
    
    // Create transform
    btTransform transform;
    transform.setIdentity();
    transform.setOrigin(BulletUtils::ToBullet(position));
    
    // Create a temporary collision object for the query
    btCollisionObject queryObject;
    queryObject.setCollisionShape(&sphere);
    queryObject.setWorldTransform(transform);
    
    // Perform contact test (overlap query)
    // This will find all objects that overlap with the sphere
    btCollisionWorld::AllHitsContactResultCallback callback;
    callback.m_collisionFilterGroup = btBroadphaseProxy::DefaultFilter;
    callback.m_collisionFilterMask = btBroadphaseProxy::AllFilter;
    
    dynamicsWorld->contactTest(&queryObject, callback);
    
    // Extract unique GameObjects
    std::set<Core::GameObject*> uniqueObjects;
    for (int i = 0; i < callback.m_collisionObjects.size(); ++i) {
        const btCollisionObject* obj = callback.m_collisionObjects[i];
        if (obj == &queryObject) {
            continue; // Skip the query object itself
        }
        
        auto* gameObject = GetGameObjectFromCollisionObject(obj);
        if (gameObject && uniqueObjects.find(gameObject) == uniqueObjects.end()) {
            uniqueObjects.insert(gameObject);
            results.push_back(gameObject);
        }
    }
#endif
    
    return results;
}

std::vector<Core::GameObject*> PhysicsQueries::OverlapBox(const Math::Vector3d& center,
                                                           const Math::Vector3d& halfExtents) {
    std::vector<Core::GameObject*> results;
    
#ifdef BULLET_PHYSICS_AVAILABLE
    auto& physicsWorld = PhysicsWorld::GetInstance();
    if (!physicsWorld.IsInitialized()) {
        return results;
    }
    
    auto* dynamicsWorld = physicsWorld.GetDynamicsWorld();
    if (!dynamicsWorld) {
        return results;
    }
    
    // Validate input
    if (halfExtents.x <= 0.0 || halfExtents.y <= 0.0 || halfExtents.z <= 0.0) {
        return results;
    }
    
    // Create box shape
    btBoxShape box(BulletUtils::ToBullet(halfExtents));
    
    // Create transform
    btTransform transform;
    transform.setIdentity();
    transform.setOrigin(BulletUtils::ToBullet(center));
    
    // Create a temporary collision object for the query
    btCollisionObject queryObject;
    queryObject.setCollisionShape(&box);
    queryObject.setWorldTransform(transform);
    
    // Perform contact test (overlap query)
    // This will find all objects that overlap with the box
    btCollisionWorld::AllHitsContactResultCallback callback;
    callback.m_collisionFilterGroup = btBroadphaseProxy::DefaultFilter;
    callback.m_collisionFilterMask = btBroadphaseProxy::AllFilter;
    
    dynamicsWorld->contactTest(&queryObject, callback);
    
    // Extract unique GameObjects
    std::set<Core::GameObject*> uniqueObjects;
    for (int i = 0; i < callback.m_collisionObjects.size(); ++i) {
        const btCollisionObject* obj = callback.m_collisionObjects[i];
        if (obj == &queryObject) {
            continue; // Skip the query object itself
        }
        
        auto* gameObject = GetGameObjectFromCollisionObject(obj);
        if (gameObject && uniqueObjects.find(gameObject) == uniqueObjects.end()) {
            uniqueObjects.insert(gameObject);
            results.push_back(gameObject);
        }
    }
#endif
    
    return results;
}

bool PhysicsQueries::CheckSphere(const Math::Vector3d& position, double radius) {
    auto overlaps = OverlapSphere(position, radius);
    return !overlaps.empty();
}

bool PhysicsQueries::CheckBox(const Math::Vector3d& center, const Math::Vector3d& halfExtents) {
    auto overlaps = OverlapBox(center, halfExtents);
    return !overlaps.empty();
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
