#include "SphereCollider.h"
#include "PhysicsWorld.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include <btBulletCollisionCommon.h>
#include <algorithm>

namespace Engine {
namespace Systems {
namespace Physics {

SphereCollider::SphereCollider(PhysicsWorld* physicsWorld) 
    : Collider(physicsWorld) {
}

SphereCollider::~SphereCollider() {
    OnDestroy();
}

void SphereCollider::SetRadius(double radius) {
    m_radius = std::max(0.001, radius);
    UpdateBulletShape();
}

bool SphereCollider::Initialize() {
    if (m_initialized) {
        return true;
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    // Create collision shape
    btCollisionShape* shape = CreateBulletShape();
    if (!shape) {
        return false;
    }
    
    // Create collision object
    m_collisionObject = std::make_unique<btCollisionObject>();
    m_collisionObject->setCollisionShape(shape);
    
    // Set user pointer to this collider
    m_collisionObject->setUserPointer(this);
    
    // Sync transform
    SyncToTransform();
    
    // Update properties
    UpdateBulletProperties();
    
    // Add to physics world
    if (m_physicsWorld) {
        m_physicsWorld->AddCollider(this);
    }
    
    m_initialized = true;
    return true;
#else
    return false;
#endif
}

btCollisionShape* SphereCollider::CreateBulletShape() {
#ifdef BULLET_PHYSICS_AVAILABLE
    // Create or update shape
    if (!m_sphereShape) {
        m_sphereShape = std::make_unique<btSphereShape>(static_cast<btScalar>(m_radius));
    } else {
        m_sphereShape->setUnscaledRadius(static_cast<btScalar>(m_radius));
    }
    
    return m_sphereShape.get();
#else
    return nullptr;
#endif
}

void SphereCollider::OnDestroy() {
    m_sphereShape.reset();
    Collider::OnDestroy();
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
