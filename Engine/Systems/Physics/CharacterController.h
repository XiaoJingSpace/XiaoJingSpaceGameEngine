#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include <memory>

// Forward declarations for Bullet Physics
class btKinematicCharacterController;
class btPairCachingGhostObject;
class btConvexShape;

namespace Engine {
namespace Systems {
namespace Physics {

// Forward declarations
class PhysicsWorld;
class CapsuleCollider;

/**
 * @brief Character Controller - 角色控制器
 * 
 * 类似于Unity的CharacterController，提供角色移动和碰撞检测
 * 不依赖物理模拟，使用离散碰撞检测
 */
class CharacterController : public Core::Component {
public:
    CharacterController();
    ~CharacterController() override;
    
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    void Update(double deltaTime) override;
    
    /**
     * @brief Move the character
     * @param motion Movement vector (relative to character)
     * @return CollisionFlags indicating what was hit
     */
    enum class CollisionFlags {
        None = 0,
        Sides = 1,
        Above = 2,
        Below = 4
    };
    
    CollisionFlags Move(const Math::Vector3d& motion);
    
    /**
     * @brief Simple move (without collision detection)
     * @param motion Movement vector
     */
    void SimpleMove(const Math::Vector3d& motion);
    
    /**
     * @brief Get current velocity
     */
    Math::Vector3d GetVelocity() const { return velocity_; }
    
    /**
     * @brief Set velocity
     */
    void SetVelocity(const Math::Vector3d& velocity) { velocity_ = velocity; }
    
    /**
     * @brief Get is grounded flag
     */
    bool GetIsGrounded() const;
    
    /**
     * @brief Get collision flags from last move
     */
    CollisionFlags GetCollisionFlags() const { return collisionFlags_; }
    
    /**
     * @brief Get height
     */
    double GetHeight() const { return height_; }
    
    /**
     * @brief Set height
     */
    void SetHeight(double height);
    
    /**
     * @brief Get radius
     */
    double GetRadius() const { return radius_; }
    
    /**
     * @brief Set radius
     */
    void SetRadius(double radius);
    
    /**
     * @brief Get center offset
     */
    Math::Vector3d GetCenter() const { return center_; }
    
    /**
     * @brief Set center offset
     */
    void SetCenter(const Math::Vector3d& center);
    
    /**
     * @brief Get slope limit (degrees)
     */
    double GetSlopeLimit() const { return slopeLimit_; }
    
    /**
     * @brief Set slope limit
     */
    void SetSlopeLimit(double limit) { slopeLimit_ = limit; }
    
    /**
     * @brief Get step offset
     */
    double GetStepOffset() const { return stepOffset_; }
    
    /**
     * @brief Set step offset
     */
    void SetStepOffset(double offset) { stepOffset_ = offset; }
    
    /**
     * @brief Get skin width
     */
    double GetSkinWidth() const { return skinWidth_; }
    
    /**
     * @brief Set skin width
     */
    void SetSkinWidth(double width) { skinWidth_ = width; }
    
    /**
     * @brief Get min move distance
     */
    double GetMinMoveDistance() const { return minMoveDistance_; }
    
    /**
     * @brief Set min move distance
     */
    void SetMinMoveDistance(double distance) { minMoveDistance_ = distance; }

private:
    double height_ = 2.0;
    double radius_ = 0.5;
    Math::Vector3d center_ = Math::Vector3d::zero;
    double slopeLimit_ = 45.0;  // degrees
    double stepOffset_ = 0.3;
    double skinWidth_ = 0.08;
    double minMoveDistance_ = 0.001;
    
    Math::Vector3d velocity_ = Math::Vector3d::zero;
    CollisionFlags collisionFlags_ = CollisionFlags::None;
    
    PhysicsWorld* physicsWorld_ = nullptr;
    
    // Bullet Physics character controller
    std::unique_ptr<btKinematicCharacterController> characterController_;
    std::unique_ptr<btPairCachingGhostObject> ghostObject_;
    std::unique_ptr<btConvexShape> collisionShape_;
    
    // Initialize Bullet character controller
    void InitializeBulletController();
    
    // Update Bullet controller properties
    void UpdateBulletProperties();
    
    // Get physics world
    PhysicsWorld* GetPhysicsWorld() const;
    
    // Check if grounded
    bool CheckGrounded();
    
    // Handle slope movement
    Math::Vector3d HandleSlope(const Math::Vector3d& motion);
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
