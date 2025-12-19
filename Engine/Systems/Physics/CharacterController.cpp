#include "CharacterController.h"
#include "PhysicsWorld.h"
#include "BulletUtils.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "../../Application/Application.h"
#include <btBulletDynamicsCommon.h>
#include <btBulletCollisionCommon.h>
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Engine {
namespace Systems {
namespace Physics {

CharacterController::CharacterController() {
}

CharacterController::~CharacterController() {
    OnDestroy();
}

ECS::ComponentTypeId CharacterController::GetTypeId() const {
    return ECS::GetComponentTypeId<CharacterController>();
}

void CharacterController::OnCreate() {
    Core::Component::OnCreate();
    
    // Get physics world
    physicsWorld_ = GetPhysicsWorld();
    
    // Initialize Bullet controller
    InitializeBulletController();
}

void CharacterController::OnDestroy() {
    // Remove from physics world
    if (characterController_ && physicsWorld_ && physicsWorld_->IsInitialized()) {
        auto* bulletWorld = physicsWorld_->GetBulletWorld();
        if (bulletWorld && ghostObject_) {
            bulletWorld->removeCollisionObject(ghostObject_.get());
            bulletWorld->removeAction(characterController_.get());
        }
    }
    
    characterController_.reset();
    ghostObject_.reset();
    collisionShape_.reset();
    
    Core::Component::OnDestroy();
}

void CharacterController::Update(double deltaTime) {
    if (!characterController_ || !physicsWorld_ || !physicsWorld_->IsInitialized()) {
        return;
    }
    
    // Apply gravity if not grounded
    if (!GetIsGrounded()) {
        Math::Vector3d gravity = physicsWorld_->GetGravity();
        velocity_ = velocity_ + gravity * deltaTime;
    } else {
        // Reset vertical velocity when grounded
        velocity_.y = std::min(0.0, velocity_.y);
    }
    
    // Move character
    double velocityMag = std::sqrt(velocity_.x * velocity_.x + velocity_.y * velocity_.y + velocity_.z * velocity_.z);
    if (velocityMag > minMoveDistance_) {
        Math::Vector3d motion = velocity_ * deltaTime;
        Move(motion);
    }
}

CharacterController::CollisionFlags CharacterController::Move(const Math::Vector3d& motion) {
    if (!characterController_ || !ghostObject_) {
        return CollisionFlags::None;
    }
    
    collisionFlags_ = CollisionFlags::None;
    
    // Handle slope movement
    Math::Vector3d adjustedMotion = HandleSlope(motion);
    
    // Move using Bullet character controller
#ifdef BULLET_PHYSICS_AVAILABLE
    btVector3 bulletMotion = BulletUtils::ToBullet(adjustedMotion);
    characterController_->setWalkDirection(bulletMotion);
    
    // Check collisions
    if (CheckGrounded()) {
        collisionFlags_ = static_cast<CollisionFlags>(
            static_cast<int>(collisionFlags_) | static_cast<int>(CollisionFlags::Below));
    }
    
    // TODO: Check side and above collisions
    // This requires checking collision contacts from ghost object
#endif
    
    // Sync position to Transform
    SyncToTransform();
    
    return collisionFlags_;
}

void CharacterController::SimpleMove(const Math::Vector3d& motion) {
    if (!characterController_) {
        return;
    }
    
    // Simple move without collision detection
    auto* transform = GetGameObject()->GetTransform();
    if (transform) {
        Math::Vector3d currentPos = transform->GetPosition();
        transform->SetPosition(currentPos + motion);
    }
    
    SyncToTransform();
}

bool CharacterController::GetIsGrounded() const {
    return CheckGrounded();
}

void CharacterController::SetHeight(double height) {
    height_ = std::max(0.1, height);
    UpdateBulletProperties();
}

void CharacterController::SetRadius(double radius) {
    radius_ = std::max(0.01, radius);
    UpdateBulletProperties();
}

void CharacterController::SetCenter(const Math::Vector3d& center) {
    center_ = center;
    UpdateBulletProperties();
}

PhysicsWorld* CharacterController::GetPhysicsWorld() const {
    if (physicsWorld_) {
        return physicsWorld_;
    }
    
    // Get from Application or singleton
    try {
        return &PhysicsWorld::GetInstance();
    } catch (...) {
        return nullptr;
    }
}

void CharacterController::InitializeBulletController() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!physicsWorld_ || !physicsWorld_->IsInitialized()) {
        return;
    }
    
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return;
    }
    
    auto* transform = gameObject->GetTransform();
    if (!transform) {
        return;
    }
    
    // Create capsule shape for character
    double halfHeight = (height_ - 2.0 * radius_) * 0.5;
    if (halfHeight < 0.0) {
        halfHeight = 0.0;
    }
    
    collisionShape_ = std::make_unique<btCapsuleShape>(
        static_cast<btScalar>(radius_),
        static_cast<btScalar>(halfHeight * 2.0)
    );
    
    // Create ghost object (for collision detection without physics simulation)
    ghostObject_ = std::make_unique<btPairCachingGhostObject>();
    ghostObject_->setCollisionShape(collisionShape_.get());
    ghostObject_->setCollisionFlags(btCollisionObject::CF_NO_CONTACT_RESPONSE);
    
    // Set initial position
    Math::Vector3d position = transform->GetPosition();
    Math::Quaterniond rotation = transform->GetRotation();
    btTransform startTransform = BulletUtils::ToBulletTransform(position, rotation);
    ghostObject_->setWorldTransform(startTransform);
    
    // Create character controller
    characterController_ = std::make_unique<btKinematicCharacterController>(
        ghostObject_.get(),
        collisionShape_.get(),
        static_cast<btScalar>(stepOffset_)
    );
    
    // Configure controller
    characterController_->setGravity(BulletUtils::ToBullet(physicsWorld_->GetGravity()));
    characterController_->setMaxSlope(static_cast<btScalar>(slopeLimit_ * M_PI / 180.0));
    characterController_->setMaxJumpHeight(0.0);  // No jumping by default
    
    // Add to physics world
    auto* bulletWorld = physicsWorld_->GetBulletWorld();
    if (bulletWorld) {
        bulletWorld->addCollisionObject(
            ghostObject_.get(),
            btBroadphaseProxy::CharacterFilter,
            btBroadphaseProxy::StaticFilter | btBroadphaseProxy::DefaultFilter
        );
        bulletWorld->addAction(characterController_.get());
    }
    
    UpdateBulletProperties();
#endif
}

void CharacterController::UpdateBulletProperties() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!characterController_ || !collisionShape_) {
        return;
    }
    
    // Recreate shape if dimensions changed
    if (collisionShape_) {
        double halfHeight = (height_ - 2.0 * radius_) * 0.5;
        if (halfHeight < 0.0) {
            halfHeight = 0.0;
        }
        
        // Update capsule shape
        btCapsuleShape* capsule = dynamic_cast<btCapsuleShape*>(collisionShape_.get());
        if (capsule) {
            capsule->setImplicitShapeDimensions(btVector3(
                static_cast<btScalar>(radius_),
                static_cast<btScalar>(halfHeight),
                static_cast<btScalar>(radius_)
            ));
        }
    }
    
    if (characterController_) {
        characterController_->setMaxSlope(static_cast<btScalar>(slopeLimit_ * M_PI / 180.0));
        characterController_->setStepHeight(static_cast<btScalar>(stepOffset_));
    }
    
    // Update ghost object position
    if (ghostObject_) {
        auto* transform = GetGameObject()->GetTransform();
        if (transform) {
            Math::Vector3d position = transform->GetPosition() + center_;
            Math::Quaterniond rotation = transform->GetRotation();
            btTransform bulletTransform = BulletUtils::ToBulletTransform(position, rotation);
            ghostObject_->setWorldTransform(bulletTransform);
        }
    }
#endif
}

bool CharacterController::CheckGrounded() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!characterController_ || !ghostObject_) {
        return false;
    }
    
    // Check if character controller is on ground
    return characterController_->onGround();
#else
    return false;
#endif
}

Math::Vector3d CharacterController::HandleSlope(const Math::Vector3d& motion) {
    // Simple slope handling - prevent movement up slopes steeper than slopeLimit
    // Full implementation would use raycast to check slope angle
    
    if (motion.y > 0.0) {
        // Moving up - check if slope is too steep
        // This is a simplified check - full implementation would raycast downward
        return motion;
    }
    
    return motion;
}

void CharacterController::SyncToTransform() {
    if (!ghostObject_ || !characterController_) {
        return;
    }
    
    auto* transform = GetGameObject()->GetTransform();
    if (!transform) {
        return;
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    // Get position from ghost object
    btTransform bulletTransform = ghostObject_->getWorldTransform();
    btVector3 bulletPos = bulletTransform.getOrigin();
    Math::Vector3d position(
        static_cast<double>(bulletPos.x()),
        static_cast<double>(bulletPos.y()),
        static_cast<double>(bulletPos.z())
    );
    
    // Subtract center offset
    position = position - center_;
    
    // Update transform
    transform->SetPosition(position);
    
    // Update rotation if needed
    btQuaternion bulletRot = bulletTransform.getRotation();
    Math::Quaterniond rotation(
        static_cast<double>(bulletRot.w()),
        static_cast<double>(bulletRot.x()),
        static_cast<double>(bulletRot.y()),
        static_cast<double>(bulletRot.z())
    );
    transform->SetRotation(rotation);
#endif
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
