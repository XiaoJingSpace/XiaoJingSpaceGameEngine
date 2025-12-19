#pragma once

#include "Joint.h"

namespace Engine {
namespace Systems {
namespace Physics {

/**
 * @brief Hinge Joint - 铰链关节
 * 
 * 类似于Unity的HingeJoint，允许围绕单个轴旋转
 */
class HingeJoint : public Joint {
public:
    HingeJoint();
    ~HingeJoint() override;
    
    ECS::ComponentTypeId GetTypeId() const override;
    
    /**
     * @brief Get motor enabled flag
     */
    bool GetUseMotor() const { return useMotor_; }
    
    /**
     * @brief Set motor enabled flag
     */
    void SetUseMotor(bool use) { useMotor_ = use; UpdateBulletConstraint(); }
    
    /**
     * @brief Get motor target velocity (radians per second)
     */
    double GetMotorTargetVelocity() const { return motorTargetVelocity_; }
    
    /**
     * @brief Set motor target velocity
     */
    void SetMotorTargetVelocity(double velocity) { motorTargetVelocity_ = velocity; UpdateBulletConstraint(); }
    
    /**
     * @brief Get motor force
     */
    double GetMotorForce() const { return motorForce_; }
    
    /**
     * @brief Set motor force
     */
    void SetMotorForce(double force) { motorForce_ = force; UpdateBulletConstraint(); }
    
    /**
     * @brief Get use limits flag
     */
    bool GetUseLimits() const { return useLimits_; }
    
    /**
     * @brief Set use limits flag
     */
    void SetUseLimits(bool use) { useLimits_ = use; UpdateBulletConstraint(); }
    
    /**
     * @brief Get minimum angle (degrees)
     */
    double GetMinAngle() const { return minAngle_; }
    
    /**
     * @brief Set minimum angle
     */
    void SetMinAngle(double angle) { minAngle_ = angle; UpdateBulletConstraint(); }
    
    /**
     * @brief Get maximum angle (degrees)
     */
    double GetMaxAngle() const { return maxAngle_; }
    
    /**
     * @brief Set maximum angle
     */
    void SetMaxAngle(double angle) { maxAngle_ = angle; UpdateBulletConstraint(); }
    
    /**
     * @brief Get spring enabled flag
     */
    bool GetUseSpring() const { return useSpring_; }
    
    /**
     * @brief Set spring enabled flag
     */
    void SetUseSpring(bool use) { useSpring_ = use; UpdateBulletConstraint(); }
    
    /**
     * @brief Get spring target position (degrees)
     */
    double GetSpringTargetPosition() const { return springTargetPosition_; }
    
    /**
     * @brief Set spring target position
     */
    void SetSpringTargetPosition(double position) { springTargetPosition_ = position; UpdateBulletConstraint(); }
    
    /**
     * @brief Get spring force
     */
    double GetSpringForce() const { return springForce_; }
    
    /**
     * @brief Set spring force
     */
    void SetSpringForce(double force) { springForce_ = force; UpdateBulletConstraint(); }
    
    /**
     * @brief Get spring damper
     */
    double GetSpringDamper() const { return springDamper_; }
    
    /**
     * @brief Set spring damper
     */
    void SetSpringDamper(double damper) { springDamper_ = damper; UpdateBulletConstraint(); }
    
    /**
     * @brief Get current angle (degrees)
     */
    double GetAngle() const;
    
    /**
     * @brief Get current angular velocity (radians per second)
     */
    double GetVelocity() const;

protected:
    btTypedConstraint* CreateBulletConstraint() override;
    void UpdateBulletConstraint() override;

private:
    bool useMotor_ = false;
    double motorTargetVelocity_ = 0.0;
    double motorForce_ = 0.0;
    
    bool useLimits_ = false;
    double minAngle_ = 0.0;
    double maxAngle_ = 0.0;
    
    bool useSpring_ = false;
    double springTargetPosition_ = 0.0;
    double springForce_ = 0.0;
    double springDamper_ = 0.0;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
