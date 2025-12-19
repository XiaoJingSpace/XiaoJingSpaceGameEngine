#include "Collider.h"
#include "Rigidbody.h"
#include "BulletUtils.h"
#include "../../Core/Transform/Transform.h"
#include "../../Core/GameObject/GameObject.h"
#include <btBulletCollisionCommon.h>

namespace Engine {
namespace Systems {
namespace Physics {

Collider::Collider(PhysicsWorld* physicsWorld)
    : m_physicsWorld(physicsWorld)
    , m_initialized(false)
{
}

Collider::~Collider() {
    Shutdown();
}

void Collider::Awake() {
    // Awake is called when component is added to GameObject
    // Initialize will be called separately
}

void Collider::OnDestroy() {
    Shutdown();
}

void Collider::Shutdown() {
    if (!m_initialized) {
        return;
    }
    
    // Remove from physics world
    if (m_physicsWorld) {
        m_physicsWorld->RemoveCollider(this);
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    // Note: We don't own the collision shape, it's created by CreateBulletShape()
    // The derived class should manage its lifetime
    m_collisionObject.reset();
#endif
    
    m_initialized = false;
}

void Collider::SetEnabled(bool enabled) {
    if (m_enabled == enabled) {
        return;
    }
    
    m_enabled = enabled;
    UpdateBulletProperties();
}

void Collider::SetIsTrigger(bool isTrigger) {
    if (m_isTrigger == isTrigger) {
        return;
    }
    
    m_isTrigger = isTrigger;
    UpdateBulletProperties();
}

void Collider::SetMaterial(const PhysicsMaterial& material) {
    m_material = material;
    UpdateBulletProperties();
}

void Collider::SetContactOffset(double offset) {
    m_contactOffset = offset;
    UpdateBulletProperties();
}

void Collider::SetCenter(const Math::Vector3d& center) {
    m_center = center;
    UpdateBulletShape();
}

Rigidbody* Collider::GetAttachedRigidbody() const {
    if (!GetGameObject()) {
        return nullptr;
    }
    
    return GetGameObject()->GetComponent<Rigidbody>();
}

void Collider::SetRigidbody(Rigidbody* rigidbody) {
    m_rigidbody = rigidbody;
}

btCollisionShape* Collider::GetBulletCollisionShape() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_collisionObject) {
        return m_collisionObject->getCollisionShape();
    }
#endif
    return nullptr;
}

void Collider::SyncToTransform() {
    // Copy Transform state to physics
    if (GetGameObject()) {
        Transform* transform = GetGameObject()->GetTransform();
        if (transform) {
            m_position = transform->position + transform->rotation.rotate(m_center);
            m_rotation = transform->rotation;
            
#ifdef BULLET_PHYSICS_AVAILABLE
            if (m_collisionObject) {
                btTransform btTransform = BulletUtils::ToBulletTransform(m_position, m_rotation);
                m_collisionObject->setWorldTransform(btTransform);
            }
#endif
        }
    }
}

void Collider::SyncFromTransform() {
    // Copy physics state to Transform (usually not needed for colliders)
    // Colliders follow Transform, they don't drive it
}

void Collider::UpdateBulletShape() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_collisionObject) {
        return;
    }
    
    // Recreate collision shape
    btCollisionShape* newShape = CreateBulletShape();
    if (newShape) {
        // Store old shape for cleanup if needed
        btCollisionShape* oldShape = m_collisionObject->getCollisionShape();
        m_collisionObject->setCollisionShape(newShape);
        
        // Note: Derived classes should manage shape lifetime
        // We don't delete oldShape here as it might be reused
        
        // Update associated rigidbody if exists
        if (m_rigidbody) {
            m_rigidbody->UpdateCollisionShape();
        }
    }
#endif
}

void Collider::UpdateBulletProperties() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_collisionObject) {
        return;
    }
    
    // Set enabled state
    if (m_enabled) {
        m_collisionObject->setCollisionFlags(
            m_collisionObject->getCollisionFlags() & ~btCollisionObject::CF_DISABLE_COLLISION
        );
    } else {
        m_collisionObject->setCollisionFlags(
            m_collisionObject->getCollisionFlags() | btCollisionObject::CF_DISABLE_COLLISION
        );
    }
    
    // Set trigger flag
    if (m_isTrigger) {
        m_collisionObject->setCollisionFlags(
            m_collisionObject->getCollisionFlags() | btCollisionObject::CF_NO_CONTACT_RESPONSE
        );
    } else {
        m_collisionObject->setCollisionFlags(
            m_collisionObject->getCollisionFlags() & ~btCollisionObject::CF_NO_CONTACT_RESPONSE
        );
    }
    
    // Set friction and restitution
    m_collisionObject->setFriction(static_cast<btScalar>(m_material.friction));
    m_collisionObject->setRestitution(static_cast<btScalar>(m_material.restitution));
    
    // Set contact processing threshold
    m_collisionObject->setContactProcessingThreshold(static_cast<btScalar>(m_contactOffset));
    
    // Set user pointer to this collider for event dispatch
    m_collisionObject->setUserPointer(this);
#endif
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
