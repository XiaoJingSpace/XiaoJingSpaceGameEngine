#include "Rigidbody.h"
#include "RigidbodyMotionState.h"
#include "Collider.h"
#include "BulletUtils.h"
#include "../../Core/Transform/Transform.h"
#include "../../Core/GameObject/GameObject.h"
#include <btBulletDynamicsCommon.h>
#include <algorithm>

namespace Engine {
namespace Systems {
namespace Physics {

Rigidbody::Rigidbody(PhysicsWorld* physicsWorld)
    : m_physicsWorld(physicsWorld)
    , m_initialized(false)
{
}

Rigidbody::~Rigidbody() {
    Shutdown();
}

void Rigidbody::Awake() {
    // Awake is called when component is added to GameObject
    // Initialize will be called separately
}

void Rigidbody::Start() {
    // Start is called before first update
    // Rigidbody should already be initialized by this point
}

void Rigidbody::OnDestroy() {
    Shutdown();
}

bool Rigidbody::Initialize(double mass, 
                          const Math::Vector3d& position, 
                          const Math::Quaterniond& rotation) {
    if (m_initialized) {
        return true;
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    m_position = position;
    m_rotation = rotation;
    m_mass = mass;
    
    // Create motion state
    m_motionState = std::make_unique<RigidbodyMotionState>(this);
    
    // Create default collision shape (box, will be updated by collider if available)
    btVector3 boxHalfExtents(0.5, 0.5, 0.5);
    m_collisionShape = std::make_unique<btBoxShape>(boxHalfExtents);
    
    // Calculate inertia
    btVector3 localInertia(0, 0, 0);
    if (mass > 0.0 && !m_isKinematic) {
        m_collisionShape->calculateLocalInertia(static_cast<btScalar>(mass), localInertia);
    }
    
    // Create rigidbody construction info
    btRigidBody::btRigidBodyConstructionInfo rbInfo(
        static_cast<btScalar>(mass),
        m_motionState.get(),
        m_collisionShape.get(),
        localInertia
    );
    
    // Create rigidbody
    m_rigidBody = std::make_unique<btRigidBody>(rbInfo);
    
    // Set initial transform
    btTransform transform = BulletUtils::ToBulletTransform(position, rotation);
    m_rigidBody->setWorldTransform(transform);
    
    // Set properties
    UpdateBulletProperties();
    
    // Add to physics world
    if (m_physicsWorld) {
        m_physicsWorld->AddRigidbody(this);
    }
    
    m_initialized = true;
    return true;
#else
    m_initialized = false;
    return false;
#endif
}

void Rigidbody::Shutdown() {
    if (!m_initialized) {
        return;
    }
    
    // Remove from physics world
    if (m_physicsWorld) {
        m_physicsWorld->RemoveRigidbody(this);
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    m_rigidBody.reset();
    m_motionState.reset();
    m_collisionShape.reset();
#endif
    
    m_initialized = false;
}

Math::Vector3d Rigidbody::GetPosition() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        const btTransform& transform = m_rigidBody->getWorldTransform();
        return BulletUtils::FromBullet(transform.getOrigin());
    }
#endif
    return m_position;
}

void Rigidbody::SetPosition(const Math::Vector3d& position) {
    m_position = position;
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        btTransform transform = m_rigidBody->getWorldTransform();
        transform.setOrigin(BulletUtils::ToBullet(position));
        m_rigidBody->setWorldTransform(transform);
        
        if (m_motionState) {
            static_cast<RigidbodyMotionState*>(m_motionState.get())->SetPosition(position);
        }
    }
#endif
}

Math::Quaterniond Rigidbody::GetRotation() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        const btTransform& transform = m_rigidBody->getWorldTransform();
        return BulletUtils::FromBullet(transform.getRotation());
    }
#endif
    return m_rotation;
}

void Rigidbody::SetRotation(const Math::Quaterniond& rotation) {
    m_rotation = rotation;
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        btTransform transform = m_rigidBody->getWorldTransform();
        transform.setRotation(BulletUtils::ToBullet(rotation));
        m_rigidBody->setWorldTransform(transform);
        
        if (m_motionState) {
            static_cast<RigidbodyMotionState*>(m_motionState.get())->SetRotation(rotation);
        }
    }
#endif
}

Math::Vector3d Rigidbody::GetEulerAngles() const {
    return GetRotation().eulerAngles();
}

void Rigidbody::SetEulerAngles(const Math::Vector3d& euler) {
    SetRotation(Math::Quaterniond::fromEulerAngles(euler));
}

Math::Vector3d Rigidbody::GetVelocity() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        return BulletUtils::FromBullet(m_rigidBody->getLinearVelocity());
    }
#endif
    return Math::Vector3d::zero;
}

void Rigidbody::SetVelocity(const Math::Vector3d& velocity) {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        m_rigidBody->setLinearVelocity(BulletUtils::ToBullet(velocity));
    }
#endif
}

Math::Vector3d Rigidbody::GetAngularVelocity() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        return BulletUtils::FromBullet(m_rigidBody->getAngularVelocity());
    }
#endif
    return Math::Vector3d::zero;
}

void Rigidbody::SetAngularVelocity(const Math::Vector3d& velocity) {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        m_rigidBody->setAngularVelocity(BulletUtils::ToBullet(velocity));
    }
#endif
}

void Rigidbody::AddForce(const Math::Vector3d& force, ForceMode mode) {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        m_rigidBody->applyCentralForce(BulletUtils::ToBullet(force));
    }
#endif
}

void Rigidbody::AddForceAtPosition(const Math::Vector3d& force, 
                                   const Math::Vector3d& position,
                                   ForceMode mode) {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        btVector3 forceVec = BulletUtils::ToBullet(force);
        btVector3 posVec = BulletUtils::ToBullet(position);
        m_rigidBody->applyForce(forceVec, posVec);
    }
#endif
}

void Rigidbody::AddRelativeForce(const Math::Vector3d& force, ForceMode mode) {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        btTransform transform = m_rigidBody->getWorldTransform();
        btVector3 worldForce = transform.getBasis() * BulletUtils::ToBullet(force);
        m_rigidBody->applyCentralForce(worldForce);
    }
#endif
}

void Rigidbody::AddTorque(const Math::Vector3d& torque, ForceMode mode) {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        m_rigidBody->applyTorque(BulletUtils::ToBullet(torque));
    }
#endif
}

void Rigidbody::AddRelativeTorque(const Math::Vector3d& torque, ForceMode mode) {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        btTransform transform = m_rigidBody->getWorldTransform();
        btVector3 worldTorque = transform.getBasis() * BulletUtils::ToBullet(torque);
        m_rigidBody->applyTorque(worldTorque);
    }
#endif
}

void Rigidbody::AddExplosionForce(double explosionForce,
                                  const Math::Vector3d& explosionPosition,
                                  double explosionRadius,
                                  double upwardsModifier,
                                  ForceMode mode) {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        btVector3 pos = BulletUtils::ToBullet(GetPosition());
        btVector3 explosionPos = BulletUtils::ToBullet(explosionPosition);
        btVector3 direction = pos - explosionPos;
        double distance = direction.length();
        
        if (distance < explosionRadius) {
            direction.normalize();
            direction += btVector3(0, static_cast<btScalar>(upwardsModifier), 0);
            direction.normalize();
            
            double force = explosionForce * (1.0 - distance / explosionRadius);
            AddForce(Math::Vector3d(direction.x(), direction.y(), direction.z()) * force, mode);
        }
    }
#endif
}

double Rigidbody::GetMass() const {
    return m_mass;
}

void Rigidbody::SetMass(double mass) {
    m_mass = mass;
    UpdateBulletProperties();
}

double Rigidbody::GetDrag() const {
    return m_drag;
}

void Rigidbody::SetDrag(double drag) {
    m_drag = drag;
    UpdateBulletProperties();
}

double Rigidbody::GetAngularDrag() const {
    return m_angularDrag;
}

void Rigidbody::SetAngularDrag(double drag) {
    m_angularDrag = drag;
    UpdateBulletProperties();
}

bool Rigidbody::GetUseGravity() const {
    return m_useGravity;
}

void Rigidbody::SetUseGravity(bool useGravity) {
    m_useGravity = useGravity;
    UpdateBulletProperties();
}

bool Rigidbody::GetIsKinematic() const {
    return m_isKinematic;
}

void Rigidbody::SetIsKinematic(bool isKinematic) {
    m_isKinematic = isKinematic;
    UpdateBulletProperties();
}

RigidbodyConstraints Rigidbody::GetConstraints() const {
    return m_constraints;
}

void Rigidbody::SetConstraints(RigidbodyConstraints constraints) {
    m_constraints = constraints;
    UpdateConstraints();
}

RigidbodyInterpolation Rigidbody::GetInterpolation() const {
    return m_interpolation;
}

void Rigidbody::SetInterpolation(RigidbodyInterpolation interpolation) {
    m_interpolation = interpolation;
    // Interpolation is handled by the rendering system, not physics
}

CollisionDetectionMode Rigidbody::GetCollisionDetectionMode() const {
    return m_collisionDetectionMode;
}

void Rigidbody::SetCollisionDetectionMode(CollisionDetectionMode mode) {
    m_collisionDetectionMode = mode;
    UpdateBulletProperties();
}

double Rigidbody::GetSleepThreshold() const {
    return m_sleepThreshold;
}

void Rigidbody::SetSleepThreshold(double threshold) {
    m_sleepThreshold = threshold;
    UpdateBulletProperties();
}

bool Rigidbody::GetIsSleeping() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        return !m_rigidBody->isActive();
    }
#endif
    return false;
}

void Rigidbody::WakeUp() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        m_rigidBody->activate(true);
    }
#endif
}

void Rigidbody::Sleep() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        m_rigidBody->activate(false);
    }
#endif
}

Math::Vector3d Rigidbody::GetCenterOfMass() const {
    return m_centerOfMass;
}

void Rigidbody::SetCenterOfMass(const Math::Vector3d& center) {
    m_centerOfMass = center;
    UpdateBulletProperties();
}

Math::Vector3d Rigidbody::GetInertiaTensor() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_rigidBody) {
        return BulletUtils::FromBullet(m_rigidBody->getLocalInertia());
    }
#endif
    return m_inertiaTensor;
}

void Rigidbody::SetInertiaTensor(const Math::Vector3d& inertia) {
    m_inertiaTensor = inertia;
    UpdateBulletProperties();
}

void Rigidbody::ResetCenterOfMass() {
    m_centerOfMass = Math::Vector3d::zero;
    UpdateBulletProperties();
}

void Rigidbody::ResetInertiaTensor() {
    m_inertiaTensor = Math::Vector3d::zero;
    UpdateBulletProperties();
}

void Rigidbody::MovePosition(const Math::Vector3d& position) {
    SetPosition(position);
}

void Rigidbody::MoveRotation(const Math::Quaterniond& rotation) {
    SetRotation(rotation);
}

void Rigidbody::SetCollider(Collider* collider) {
    m_collider = collider;
    UpdateCollisionShape();
}

void Rigidbody::SyncToTransform() {
    // Copy physics state to Transform
    if (m_rigidBody && GetGameObject()) {
        Transform* transform = GetGameObject()->GetTransform();
        if (transform) {
            const btTransform& btTransform = m_rigidBody->getWorldTransform();
            transform->position = BulletUtils::FromBullet(btTransform.getOrigin());
            transform->rotation = BulletUtils::FromBullet(btTransform.getRotation());
            transform->UpdateLocalTransform();
        }
    }
}

void Rigidbody::SyncFromTransform() {
    // Copy Transform state to physics
    if (GetGameObject()) {
        Transform* transform = GetGameObject()->GetTransform();
        if (transform) {
            m_position = transform->position;
            m_rotation = transform->rotation;
            
            if (m_rigidBody) {
                btTransform btTransform = BulletUtils::ToBulletTransform(m_position, m_rotation);
                m_rigidBody->setWorldTransform(btTransform);
            }
        }
    }
}

void Rigidbody::UpdateBulletProperties() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_rigidBody) {
        return;
    }
    
    // Set damping
    m_rigidBody->setDamping(static_cast<btScalar>(m_drag), static_cast<btScalar>(m_angularDrag));
    
    // Set gravity
    m_rigidBody->setGravity(m_useGravity ? 
        BulletUtils::ToBullet(Math::Vector3d(0, -9.81, 0)) : 
        btVector3(0, 0, 0));
    
    // Set kinematic
    if (m_isKinematic) {
        m_rigidBody->setCollisionFlags(m_rigidBody->getCollisionFlags() | btCollisionObject::CF_KINEMATIC_OBJECT);
        m_rigidBody->setActivationState(DISABLE_DEACTIVATION);
    } else {
        m_rigidBody->setCollisionFlags(m_rigidBody->getCollisionFlags() & ~btCollisionObject::CF_KINEMATIC_OBJECT);
        m_rigidBody->setActivationState(ACTIVE_TAG);
    }
    
    // Set collision detection mode
    int flags = BulletUtils::ToBulletCollisionFlags(m_collisionDetectionMode);
    m_rigidBody->setCollisionFlags((m_rigidBody->getCollisionFlags() & ~0x000F) | flags);
    
    // Set sleep threshold
    m_rigidBody->setSleepingThresholds(static_cast<btScalar>(m_sleepThreshold), static_cast<btScalar>(m_sleepThreshold));
    
    // Update mass and inertia
    if (m_mass > 0.0 && !m_isKinematic) {
        btVector3 localInertia(0, 0, 0);
        if (m_collisionShape) {
            m_collisionShape->calculateLocalInertia(static_cast<btScalar>(m_mass), localInertia);
        }
        m_rigidBody->setMassProps(static_cast<btScalar>(m_mass), localInertia);
    } else {
        m_rigidBody->setMassProps(0.0, btVector3(0, 0, 0));
    }
    
    UpdateConstraints();
#endif
}

void Rigidbody::UpdateConstraints() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_rigidBody) {
        return;
    }
    
    // Apply constraints by setting linear/angular factors
    btVector3 linearFactor(1, 1, 1);
    btVector3 angularFactor(1, 1, 1);
    
    if ((static_cast<uint32_t>(m_constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezePositionX)) != 0) {
        linearFactor.setX(0);
    }
    if ((static_cast<uint32_t>(m_constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezePositionY)) != 0) {
        linearFactor.setY(0);
    }
    if ((static_cast<uint32_t>(m_constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezePositionZ)) != 0) {
        linearFactor.setZ(0);
    }
    if ((static_cast<uint32_t>(m_constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezeRotationX)) != 0) {
        angularFactor.setX(0);
    }
    if ((static_cast<uint32_t>(m_constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezeRotationY)) != 0) {
        angularFactor.setY(0);
    }
    if ((static_cast<uint32_t>(m_constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezeRotationZ)) != 0) {
        angularFactor.setZ(0);
    }
    
    m_rigidBody->setLinearFactor(linearFactor);
    m_rigidBody->setAngularFactor(angularFactor);
#endif
}

void Rigidbody::UpdateCollisionShape() {
    // Update collision shape from collider if available
    if (m_collider) {
        btCollisionShape* shape = m_collider->GetBulletCollisionShape();
        if (shape && m_rigidBody) {
            // Don't reset m_collisionShape as it's owned by the collider
            m_rigidBody->setCollisionShape(shape);
            UpdateBulletProperties();
        }
    }
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
