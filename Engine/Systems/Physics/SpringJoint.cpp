#include "SpringJoint.h"
#include "Rigidbody.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include <btBulletDynamicsCommon.h>

namespace Engine {
namespace Systems {
namespace Physics {

SpringJoint::SpringJoint() {
}

SpringJoint::~SpringJoint() {
}

ECS::ComponentTypeId SpringJoint::GetTypeId() const {
    return ECS::GetComponentTypeId<SpringJoint>();
}

btTypedConstraint* SpringJoint::CreateBulletConstraint() {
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
    
    // Create spring constraint using btPoint2PointConstraint with spring parameters
    // Note: Bullet Physics doesn't have a direct spring joint, so we use a generic 6DOF constraint
    // For simplicity, we'll use btPoint2PointConstraint and apply spring forces manually
    btPoint2PointConstraint* spring = new btPoint2PointConstraint(
        *bulletRbA,
        *bulletRbB,
        BulletUtils::ToBullet(worldAnchorA),
        BulletUtils::ToBullet(worldAnchorB)
    );
    
    // TODO: Implement proper spring behavior using btGeneric6DofSpringConstraint
    // or apply spring forces manually in Update
    
    return spring;
#else
    return nullptr;
#endif
}

void SpringJoint::UpdateBulletConstraint() {
    Joint::UpdateBulletConstraint();
    
    // TODO: Update spring parameters
    // This would require using btGeneric6DofSpringConstraint or manual force application
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
