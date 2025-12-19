#include "HingeJoint.h"
#include "Rigidbody.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include <btBulletDynamicsCommon.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Engine {
namespace Systems {
namespace Physics {

HingeJoint::HingeJoint() {
}

HingeJoint::~HingeJoint() {
}

ECS::ComponentTypeId HingeJoint::GetTypeId() const {
    return ECS::GetComponentTypeId<HingeJoint>();
}

btTypedConstraint* HingeJoint::CreateBulletConstraint() {
#ifdef BULLET_PHYSICS_AVAILABLE
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return nullptr;
    }
    
    Rigidbody* rbA = gameObject->GetComponent<Rigidbody>();
    if (!rbA || !rbA->GetBulletRigidBody()) {
        return nullptr;
    }
    
    btRigidBody* bulletRbA = rbA->GetBulletRigidBody();
    btRigidBody* bulletRbB = nullptr;
    
    if (connectedBody_ && connectedBody_->GetBulletRigidBody()) {
        bulletRbB = connectedBody_->GetBulletRigidBody();
    }
    
    // Calculate world anchor positions
    Math::Vector3d worldAnchorA = rbA->GetPosition() + anchor_;
    Math::Vector3d worldAnchorB = worldAnchorA;
    
    if (bulletRbB) {
        worldAnchorB = connectedBody_->GetPosition() + connectedAnchor_;
    }
    
    // Calculate world axis
    Math::Quaterniond rotationA = rbA->GetRotation();
    Math::Vector3d worldAxis = rotationA * axis_;
    
    // Create hinge constraint
    btHingeConstraint* hinge = new btHingeConstraint(
        *bulletRbA,
        bulletRbB ? *bulletRbB : btTransform::getIdentity(),
        BulletUtils::ToBullet(worldAnchorA),
        bulletRbB ? BulletUtils::ToBullet(worldAnchorB) : btVector3(0, 0, 0),
        BulletUtils::ToBullet(worldAxis),
        bulletRbB ? BulletUtils::ToBullet(worldAxis) : btVector3(0, 0, 0),
        true  // useReferenceFrameA
    );
    
    // Configure limits
    if (useLimits_) {
        hinge->setLimit(
            static_cast<btScalar>(minAngle_ * M_PI / 180.0),
            static_cast<btScalar>(maxAngle_ * M_PI / 180.0)
        );
    } else {
        hinge->setLimit(1.0, -1.0);  // No limits
    }
    
    // Configure motor
    if (useMotor_) {
        hinge->enableAngularMotor(true, 
            static_cast<btScalar>(motorTargetVelocity_),
            static_cast<btScalar>(motorForce_));
    } else {
        hinge->enableAngularMotor(false, 0.0, 0.0);
    }
    
    return hinge;
#else
    return nullptr;
#endif
}

void HingeJoint::UpdateBulletConstraint() {
    Joint::UpdateBulletConstraint();
    
#ifdef BULLET_PHYSICS_AVAILABLE
    btHingeConstraint* hinge = dynamic_cast<btHingeConstraint*>(constraint_.get());
    if (!hinge) {
        return;
    }
    
    // Update limits
    if (useLimits_) {
        hinge->setLimit(
            static_cast<btScalar>(minAngle_ * M_PI / 180.0),
            static_cast<btScalar>(maxAngle_ * M_PI / 180.0)
        );
    } else {
        hinge->setLimit(1.0, -1.0);
    }
    
    // Update motor
    if (useMotor_) {
        hinge->enableAngularMotor(true,
            static_cast<btScalar>(motorTargetVelocity_),
            static_cast<btScalar>(motorForce_));
    } else {
        hinge->enableAngularMotor(false, 0.0, 0.0);
    }
    
    // TODO: Spring support (requires btGeneric6DofSpringConstraint or custom implementation)
#endif
}

double HingeJoint::GetAngle() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    btHingeConstraint* hinge = dynamic_cast<btHingeConstraint*>(constraint_.get());
    if (hinge) {
        return hinge->getHingeAngle() * 180.0 / M_PI;
    }
#endif
    return 0.0;
}

double HingeJoint::GetVelocity() const {
#ifdef BULLET_PHYSICS_AVAILABLE
    btHingeConstraint* hinge = dynamic_cast<btHingeConstraint*>(constraint_.get());
    if (hinge) {
        auto* rbA = GetGameObject()->GetComponent<Rigidbody>();
        if (rbA && rbA->GetBulletRigidBody()) {
            Math::Vector3d angularVel = rbA->GetAngularVelocity();
            Math::Vector3d worldAxis = rbA->GetRotation() * axis_;
            return Math::Vector3d::dot(angularVel, worldAxis);
        }
    }
#endif
    return 0.0;
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
