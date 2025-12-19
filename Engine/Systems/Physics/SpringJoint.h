#pragma once

#include "Joint.h"

namespace Engine {
namespace Systems {
namespace Physics {

/**
 * @brief Spring Joint - 弹簧关节
 * 
 * 类似于Unity的SpringJoint，在两个刚体之间创建弹簧连接
 */
class SpringJoint : public Joint {
public:
    SpringJoint();
    ~SpringJoint() override;
    
    ECS::ComponentTypeId GetTypeId() const override;
    
    /**
     * @brief Get spring force
     */
    double GetSpring() const { return spring_; }
    
    /**
     * @brief Set spring force
     */
    void SetSpring(double spring) { spring_ = spring; UpdateBulletConstraint(); }
    
    /**
     * @brief Get damper
     */
    double GetDamper() const { return damper_; }
    
    /**
     * @brief Set damper
     */
    void SetDamper(double damper) { damper_ = damper; UpdateBulletConstraint(); }
    
    /**
     * @brief Get minimum distance
     */
    double GetMinDistance() const { return minDistance_; }
    
    /**
     * @brief Set minimum distance
     */
    void SetMinDistance(double distance) { minDistance_ = distance; UpdateBulletConstraint(); }
    
    /**
     * @brief Get maximum distance
     */
    double GetMaxDistance() const { return maxDistance_; }
    
    /**
     * @brief Set maximum distance
     */
    void SetMaxDistance(double distance) { maxDistance_ = distance; UpdateBulletConstraint(); }
    
    /**
     * @brief Get tolerance
     */
    double GetTolerance() const { return tolerance_; }
    
    /**
     * @brief Set tolerance
     */
    void SetTolerance(double tolerance) { tolerance_ = tolerance; UpdateBulletConstraint(); }

protected:
    btTypedConstraint* CreateBulletConstraint() override;
    void UpdateBulletConstraint() override;

private:
    double spring_ = 50.0;
    double damper_ = 0.0;
    double minDistance_ = 0.0;
    double maxDistance_ = 0.0;
    double tolerance_ = 0.25;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
