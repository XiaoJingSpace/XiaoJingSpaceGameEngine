#include "CharacterJoint.h"
#include "Rigidbody.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Math/Quaterniond.h"
#include <btBulletDynamicsCommon.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Engine {
namespace Systems {
namespace Physics {

CharacterJoint::CharacterJoint() {
}

CharacterJoint::~CharacterJoint() {
}

ECS::ComponentTypeId CharacterJoint::GetTypeId() const {
    return ECS::GetComponentTypeId<CharacterJoint>();
}

btTypedConstraint* CharacterJoint::CreateBulletConstraint() {
#ifdef BULLET_PHYSICS_AVAILABLE
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    Rigidbody* rbA = gameObject->GetComponent<Rigidbody>();
    if (!rbA || !rbA->GetBulletRigidBody()) {
        return nullptr;
    }
    
    if (!connectedBody_ || !connectedBody_->GetBulletRigidBody()) {
        return nullptr;
    }
    
    btRigidBody* bulletRbA = rbA->GetBulletRigidBody();
    btRigidBody* bulletRbB = connectedBody_->GetBulletRigidBody();
    
    // Calculate world anchor positions
    Math::Vector3d worldAnchorA = rbA->GetPosition() + anchor_;
    Math::Vector3d worldAnchorB = connectedBody_->GetPosition() + connectedAnchor_;
    
    // Get rotations
    Math::Quaterniond rotationA = rbA->GetRotation();
    Math::Quaterniond rotationB = connectedBody_->GetRotation();
    
    // Create transform for constraint frame A
    btTransform frameA;
    frameA.setOrigin(BulletUtils::ToBullet(worldAnchorA));
    frameA.setRotation(BulletUtils::ToBullet(rotationA));
    
    // Create transform for constraint frame B
    btTransform frameB;
    frameB.setOrigin(BulletUtils::ToBullet(worldAnchorB));
    frameB.setRotation(BulletUtils::ToBullet(rotationB));
    
    // Create generic 6DOF constraint with spring support
    btGeneric6DofSpringConstraint* character = new btGeneric6DofSpringConstraint(
        *bulletRbA,
        *bulletRbB,
        frameA,
        frameB,
        true  // useLinearReferenceFrameA
    );
    
    // Lock linear movement (character joints don't allow translation)
    character->setLinearLowerLimit(btVector3(0, 0, 0));
    character->setLinearUpperLimit(btVector3(0, 0, 0));
    
    // Set angular limits (twist and swing)
    // Convert degrees to radians
    double lowTwistRad = lowTwistLimit_ * M_PI / 180.0;
    double highTwistRad = highTwistLimit_ * M_PI / 180.0;
    double swing1Rad = swing1Limit_ * M_PI / 180.0;
    double swing2Rad = swing2Limit_ * M_PI / 180.0;
    
    // Set angular limits
    // Note: Bullet's 6DOF constraint uses Euler angles, which can have gimbal lock issues
    // For a proper character joint, we'd need to use cone twist constraint or custom implementation
    character->setAngularLowerLimit(btVector3(
        static_cast<btScalar>(lowTwistRad),
        static_cast<btScalar>(-swing1Rad),
        static_cast<btScalar>(-swing2Rad)
    ));
    character->setAngularUpperLimit(btVector3(
        static_cast<btScalar>(highTwistRad),
        static_cast<btScalar>(swing1Rad),
        static_cast<btScalar>(swing2Rad)
    ));
    
    // Enable springs
    for (int i = 0; i < 6; ++i) {
        character->enableSpring(i, false);
    }
    
    // Configure twist spring
    if (twistSpringEnabled_) {
        character->enableSpring(3, true);  // Angular X (twist)
        character->setStiffness(3, static_cast<btScalar>(twistSpringForce_));
        character->setDamping(3, static_cast<btScalar>(twistSpringDamper_));
    }
    
    // Configure swing springs
    if (swingSpringEnabled_) {
        character->enableSpring(4, true);  // Angular Y (swing 1)
        character->enableSpring(5, true);  // Angular Z (swing 2)
        character->setStiffness(4, static_cast<btScalar>(swingSpringForce_));
        character->setStiffness(5, static_cast<btScalar>(swingSpringForce_));
        character->setDamping(4, static_cast<btScalar>(swingSpringDamper_));
        character->setDamping(5, static_cast<btScalar>(swingSpringDamper_));
    }
    
    return character;
#else
    return nullptr;
#endif
}

void CharacterJoint::UpdateBulletConstraint() {
    Joint::UpdateBulletConstraint();
    
#ifdef BULLET_PHYSICS_AVAILABLE
    btGeneric6DofSpringConstraint* character = dynamic_cast<btGeneric6DofSpringConstraint*>(constraint_.get());
    if (!character) {
        return;
    }
    
    // Update angular limits
    double lowTwistRad = lowTwistLimit_ * M_PI / 180.0;
    double highTwistRad = highTwistLimit_ * M_PI / 180.0;
    double swing1Rad = swing1Limit_ * M_PI / 180.0;
    double swing2Rad = swing2Limit_ * M_PI / 180.0;
    
    character->setAngularLowerLimit(btVector3(
        static_cast<btScalar>(lowTwistRad),
        static_cast<btScalar>(-swing1Rad),
        static_cast<btScalar>(-swing2Rad)
    ));
    character->setAngularUpperLimit(btVector3(
        static_cast<btScalar>(highTwistRad),
        static_cast<btScalar>(swing1Rad),
        static_cast<btScalar>(swing2Rad)
    ));
    
    // Update springs
    if (twistSpringEnabled_) {
        character->enableSpring(3, true);
        character->setStiffness(3, static_cast<btScalar>(twistSpringForce_));
        character->setDamping(3, static_cast<btScalar>(twistSpringDamper_));
    } else {
        character->enableSpring(3, false);
    }
    
    if (swingSpringEnabled_) {
        character->enableSpring(4, true);
        character->enableSpring(5, true);
        character->setStiffness(4, static_cast<btScalar>(swingSpringForce_));
        character->setStiffness(5, static_cast<btScalar>(swingSpringForce_));
        character->setDamping(4, static_cast<btScalar>(swingSpringDamper_));
        character->setDamping(5, static_cast<btScalar>(swingSpringDamper_));
    } else {
        character->enableSpring(4, false);
        character->enableSpring(5, false);
    }
#endif
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
