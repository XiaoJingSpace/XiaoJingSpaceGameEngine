#pragma once

#include "Joint.h"

namespace Engine {
namespace Systems {
namespace Physics {

/**
 * @brief Character Joint - 角色关节
 * 
 * 类似于Unity的CharacterJoint，用于角色动画的关节连接
 * 支持每个轴的独立限制和弹簧
 */
class CharacterJoint : public Joint {
public:
    CharacterJoint();
    ~CharacterJoint() override;
    
    ECS::ComponentTypeId GetTypeId() const override;
    
    /**
     * @brief Get low twist limit (degrees)
     */
    double GetLowTwistLimit() const { return lowTwistLimit_; }
    
    /**
     * @brief Set low twist limit
     */
    void SetLowTwistLimit(double limit) { lowTwistLimit_ = limit; UpdateBulletConstraint(); }
    
    /**
     * @brief Get high twist limit (degrees)
     */
    double GetHighTwistLimit() const { return highTwistLimit_; }
    
    /**
     * @brief Set high twist limit
     */
    void SetHighTwistLimit(double limit) { highTwistLimit_ = limit; UpdateBulletConstraint(); }
    
    /**
     * @brief Get swing 1 limit (degrees)
     */
    double GetSwing1Limit() const { return swing1Limit_; }
    
    /**
     * @brief Set swing 1 limit
     */
    void SetSwing1Limit(double limit) { swing1Limit_ = limit; UpdateBulletConstraint(); }
    
    /**
     * @brief Get swing 2 limit (degrees)
     */
    double GetSwing2Limit() const { return swing2Limit_; }
    
    /**
     * @brief Set swing 2 limit
     */
    void SetSwing2Limit(double limit) { swing2Limit_ = limit; UpdateBulletConstraint(); }
    
    /**
     * @brief Get twist spring enabled
     */
    bool GetTwistSpringEnabled() const { return twistSpringEnabled_; }
    
    /**
     * @brief Set twist spring enabled
     */
    void SetTwistSpringEnabled(bool enabled) { twistSpringEnabled_ = enabled; UpdateBulletConstraint(); }
    
    /**
     * @brief Get twist spring force
     */
    double GetTwistSpringForce() const { return twistSpringForce_; }
    
    /**
     * @brief Set twist spring force
     */
    void SetTwistSpringForce(double force) { twistSpringForce_ = force; UpdateBulletConstraint(); }
    
    /**
     * @brief Get twist spring damper
     */
    double GetTwistSpringDamper() const { return twistSpringDamper_; }
    
    /**
     * @brief Set twist spring damper
     */
    void SetTwistSpringDamper(double damper) { twistSpringDamper_ = damper; UpdateBulletConstraint(); }
    
    /**
     * @brief Get swing spring enabled
     */
    bool GetSwingSpringEnabled() const { return swingSpringEnabled_; }
    
    /**
     * @brief Set swing spring enabled
     */
    void SetSwingSpringEnabled(bool enabled) { swingSpringEnabled_ = enabled; UpdateBulletConstraint(); }
    
    /**
     * @brief Get swing spring force
     */
    double GetSwingSpringForce() const { return swingSpringForce_; }
    
    /**
     * @brief Set swing spring force
     */
    void SetSwingSpringForce(double force) { swingSpringForce_ = force; UpdateBulletConstraint(); }
    
    /**
     * @brief Get swing spring damper
     */
    double GetSwingSpringDamper() const { return swingSpringDamper_; }
    
    /**
     * @brief Set swing spring damper
     */
    void SetSwingSpringDamper(double damper) { swingSpringDamper_ = damper; UpdateBulletConstraint(); }

protected:
    btTypedConstraint* CreateBulletConstraint() override;
    void UpdateBulletConstraint() override;

private:
    double lowTwistLimit_ = -45.0;
    double highTwistLimit_ = 45.0;
    double swing1Limit_ = 20.0;
    double swing2Limit_ = 20.0;
    
    bool twistSpringEnabled_ = false;
    double twistSpringForce_ = 0.0;
    double twistSpringDamper_ = 0.0;
    
    bool swingSpringEnabled_ = false;
    double swingSpringForce_ = 0.0;
    double swingSpringDamper_ = 0.0;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
