#include "CapsuleCollider.h"
#include "PhysicsWorld.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include <btBulletCollisionCommon.h>
#include <algorithm>

namespace Engine {
namespace Systems {
namespace Physics {

CapsuleCollider::CapsuleCollider(PhysicsWorld* physicsWorld) 
    : Collider(physicsWorld) {
}

CapsuleCollider::~CapsuleCollider() {
    OnDestroy();
}

void CapsuleCollider::SetRadius(double radius) {
    m_radius = std::max(0.001, radius);
    UpdateBulletShape();
}

void CapsuleCollider::SetHeight(double height) {
    m_height = std::max(0.001, height);
    UpdateBulletShape();
}

void CapsuleCollider::SetDirection(Direction direction) {
    m_direction = direction;
    UpdateBulletShape();
}

bool CapsuleCollider::Initialize() {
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

btCollisionShape* CapsuleCollider::CreateBulletShape() {
#ifdef BULLET_PHYSICS_AVAILABLE
    // Create shape based on direction
    if (!m_capsuleShape) {
        switch (m_direction) {
            case Direction::X:
                m_capsuleShape = std::make_unique<btCapsuleShapeX>(
                    static_cast<btScalar>(m_radius), 
                    static_cast<btScalar>(m_height)
                );
                break;
            case Direction::Y:
                m_capsuleShape = std::make_unique<btCapsuleShape>(
                    static_cast<btScalar>(m_radius), 
                    static_cast<btScalar>(m_height)
                );
                break;
            case Direction::Z:
                m_capsuleShape = std::make_unique<btCapsuleShapeZ>(
                    static_cast<btScalar>(m_radius), 
                    static_cast<btScalar>(m_height)
                );
                break;
        }
    } else {
        // Recreate shape if direction changed
        m_capsuleShape.reset();
        switch (m_direction) {
            case Direction::X:
                m_capsuleShape = std::make_unique<btCapsuleShapeX>(
                    static_cast<btScalar>(m_radius), 
                    static_cast<btScalar>(m_height)
                );
                break;
            case Direction::Y:
                m_capsuleShape = std::make_unique<btCapsuleShape>(
                    static_cast<btScalar>(m_radius), 
                    static_cast<btScalar>(m_height)
                );
                break;
            case Direction::Z:
                m_capsuleShape = std::make_unique<btCapsuleShapeZ>(
                    static_cast<btScalar>(m_radius), 
                    static_cast<btScalar>(m_height)
                );
                break;
        }
    }
    
    return m_capsuleShape.get();
#else
    return nullptr;
#endif
}

void CapsuleCollider::OnDestroy() {
    m_capsuleShape.reset();
    Collider::OnDestroy();
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
