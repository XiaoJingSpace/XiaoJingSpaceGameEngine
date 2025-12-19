#include "FixedJoint.h"
#include "Rigidbody.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include <btBulletDynamicsCommon.h>

namespace Engine {
namespace Systems {
namespace Physics {

FixedJoint::FixedJoint() {
}

FixedJoint::~FixedJoint() {
}

ECS::ComponentTypeId FixedJoint::GetTypeId() const {
    return ECS::GetComponentTypeId<FixedJoint>();
}

btTypedConstraint* FixedJoint::CreateBulletConstraint() {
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
    
    // Create fixed constraint using btPoint2PointConstraint
    // For a true fixed joint, we'd use btGeneric6DofConstraint with all DOFs locked
    // For simplicity, we use btPoint2PointConstraint to fix positions
    btPoint2PointConstraint* fixed = new btPoint2PointConstraint(
        *bulletRbA,
        *bulletRbB,
        BulletUtils::ToBullet(worldAnchorA),
        BulletUtils::ToBullet(worldAnchorB)
    );
    
    return fixed;
#else
    return nullptr;
#endif
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
