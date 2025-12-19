#include "Joint.h"
#include "Rigidbody.h"
#include "PhysicsWorld.h"
#include "../../Application/Application.h"
#include "../../Core/GameObject/GameObject.h"
#include <limits>

namespace Engine {
namespace Systems {
namespace Physics {

Joint::Joint() {
}

Joint::~Joint() {
    OnDestroy();
}

ECS::ComponentTypeId Joint::GetTypeId() const {
    return ECS::GetComponentTypeId<Joint>();
}

void Joint::OnCreate() {
    Core::Component::OnCreate();
    
    // Get physics world from Application
    try {
        auto& app = Application::Get();
        // Use PhysicsWorld singleton instead
        physicsWorld_ = &PhysicsWorld::GetInstance();
    } catch (...) {
        physicsWorld_ = nullptr;
    }
}

void Joint::OnDestroy() {
    // Remove constraint from physics world
    if (constraint_ && physicsWorld_ && physicsWorld_->IsInitialized()) {
        auto* bulletWorld = physicsWorld_->GetBulletWorld();
        if (bulletWorld) {
            bulletWorld->removeConstraint(constraint_.get());
        }
    }
    
    constraint_.reset();
    Core::Component::OnDestroy();
}

void Joint::SetConnectedBody(Rigidbody* body) {
    if (connectedBody_ == body) {
        return;
    }
    
    connectedBody_ = body;
    
    // Recreate constraint if already created
    if (constraint_) {
        UpdateBulletConstraint();
    }
}

void Joint::SetAnchor(const Math::Vector3d& anchor) {
    anchor_ = anchor;
    UpdateBulletConstraint();
}

void Joint::SetConnectedAnchor(const Math::Vector3d& anchor) {
    connectedAnchor_ = anchor;
    UpdateBulletConstraint();
}

void Joint::SetAxis(const Math::Vector3d& axis) {
    axis_ = axis.normalized();
    UpdateBulletConstraint();
}

void Joint::UpdateBulletConstraint() {
    // This is a base implementation
    // Derived classes should override CreateBulletConstraint and call it here
    if (constraint_ && physicsWorld_ && physicsWorld_->IsInitialized()) {
        auto* bulletWorld = physicsWorld_->GetBulletWorld();
        if (bulletWorld) {
            bulletWorld->removeConstraint(constraint_.get());
        }
    }
    
    constraint_.reset();
    
    // Recreate constraint
    btTypedConstraint* newConstraint = CreateBulletConstraint();
    if (newConstraint && physicsWorld_ && physicsWorld_->IsInitialized()) {
        constraint_.reset(newConstraint);
        
        // Set break force/torque
        constraint_->setBreakingImpulseThreshold(static_cast<btScalar>(breakForce_));
        
        // Add to physics world
        auto* bulletWorld = physicsWorld_->GetBulletWorld();
        if (bulletWorld) {
            bulletWorld->addConstraint(constraint_.get(), !enableCollision_);
        }
    }
}

PhysicsWorld* Joint::GetPhysicsWorld() const {
    return physicsWorld_;
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
