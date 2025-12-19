#pragma once

#include "Joint.h"

namespace Engine {
namespace Systems {
namespace Physics {

/**
 * @brief Fixed Joint - 固定关节
 * 
 * 类似于Unity的FixedJoint，将两个刚体固定在一起
 */
class FixedJoint : public Joint {
public:
    FixedJoint();
    ~FixedJoint() override;
    
    ECS::ComponentTypeId GetTypeId() const override;

protected:
    btTypedConstraint* CreateBulletConstraint() override;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
