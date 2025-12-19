#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include <memory>

// Forward declarations for Bullet Physics
class btTypedConstraint;
class btRigidBody;

namespace Engine {
namespace Systems {
namespace Physics {

// Forward declarations
class Rigidbody;
class PhysicsWorld;

/**
 * @brief Base class for all physics joints
 * 
 * Unity-style joint component base class
 */
class Joint : public Core::Component {
public:
    Joint();
    virtual ~Joint() override;
    
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    
    /**
     * @brief Get connected rigidbody
     */
    Rigidbody* GetConnectedBody() const { return connectedBody_; }
    
    /**
     * @brief Set connected rigidbody
     */
    void SetConnectedBody(Rigidbody* body);
    
    /**
     * @brief Get anchor position (in local space)
     */
    Math::Vector3d GetAnchor() const { return anchor_; }
    
    /**
     * @brief Set anchor position
     */
    void SetAnchor(const Math::Vector3d& anchor);
    
    /**
     * @brief Get connected anchor position (in connected body's local space)
     */
    Math::Vector3d GetConnectedAnchor() const { return connectedAnchor_; }
    
    /**
     * @brief Set connected anchor position
     */
    void SetConnectedAnchor(const Math::Vector3d& anchor);
    
    /**
     * @brief Get axis (for hinge/spring joints)
     */
    Math::Vector3d GetAxis() const { return axis_; }
    
    /**
     * @brief Set axis
     */
    void SetAxis(const Math::Vector3d& axis);
    
    /**
     * @brief Get break force
     */
    double GetBreakForce() const { return breakForce_; }
    
    /**
     * @brief Set break force (0 = never break)
     */
    void SetBreakForce(double force) { breakForce_ = force; }
    
    /**
     * @brief Get break torque
     */
    double GetBreakTorque() const { return breakTorque_; }
    
    /**
     * @brief Set break torque (0 = never break)
     */
    void SetBreakTorque(double torque) { breakTorque_ = torque; }
    
    /**
     * @brief Get enable collision flag
     */
    bool GetEnableCollision() const { return enableCollision_; }
    
    /**
     * @brief Set enable collision flag
     */
    void SetEnableCollision(bool enable) { enableCollision_ = enable; }
    
    /**
     * @brief Get the underlying Bullet constraint
     */
    btTypedConstraint* GetBulletConstraint() const { return constraint_.get(); }

protected:
    Rigidbody* connectedBody_ = nullptr;
    Math::Vector3d anchor_ = Math::Vector3d::zero;
    Math::Vector3d connectedAnchor_ = Math::Vector3d::zero;
    Math::Vector3d axis_ = Math::Vector3d::up;
    double breakForce_ = std::numeric_limits<double>::infinity();
    double breakTorque_ = std::numeric_limits<double>::infinity();
    bool enableCollision_ = false;
    
    std::unique_ptr<btTypedConstraint> constraint_;
    PhysicsWorld* physicsWorld_ = nullptr;
    
    // Create Bullet constraint (implemented by derived classes)
    virtual btTypedConstraint* CreateBulletConstraint() = 0;
    
    // Update Bullet constraint properties
    virtual void UpdateBulletConstraint();
    
    // Get physics world
    PhysicsWorld* GetPhysicsWorld() const;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
