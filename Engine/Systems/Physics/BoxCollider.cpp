#include "BoxCollider.h"
#include "PhysicsWorld.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include <btBulletCollisionCommon.h>
#include <algorithm>

namespace Engine {
namespace Systems {
namespace Physics {

BoxCollider::BoxCollider(PhysicsWorld* physicsWorld) 
    : Collider(physicsWorld) {
}

BoxCollider::~BoxCollider() {
    OnDestroy();
}

void BoxCollider::SetSize(const Math::Vector3d& size) {
    m_size.x = std::max(0.001, size.x);
    m_size.y = std::max(0.001, size.y);
    m_size.z = std::max(0.001, size.z);
    UpdateBulletShape();
}

bool BoxCollider::Initialize() {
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

btCollisionShape* BoxCollider::CreateBulletShape() {
#ifdef BULLET_PHYSICS_AVAILABLE
    // Calculate half extents
    btVector3 halfExtents(
        static_cast<btScalar>(m_size.x * 0.5),
        static_cast<btScalar>(m_size.y * 0.5),
        static_cast<btScalar>(m_size.z * 0.5)
    );
    
    // Create or update shape
    if (!m_boxShape) {
        m_boxShape = std::make_unique<btBoxShape>(halfExtents);
    } else {
        m_boxShape->setImplicitShapeDimensions(halfExtents);
    }
    
    return m_boxShape.get();
#else
    return nullptr;
#endif
}

void BoxCollider::OnDestroy() {
    m_boxShape.reset();
    Collider::OnDestroy();
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
