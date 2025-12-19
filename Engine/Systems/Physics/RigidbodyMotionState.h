#pragma once

#include "../../Core/Math/Math.h"
#include <btBulletDynamicsCommon.h>

namespace Engine {
namespace Systems {
namespace Physics {

// Forward declaration
class Rigidbody;

/**
 * @brief Custom motion state for synchronizing Bullet Physics with Transform
 * 
 * This motion state allows Bullet Physics to read/write transform data
 * without directly modifying the Transform component.
 */
class RigidbodyMotionState : public btMotionState {
public:
    RigidbodyMotionState(Rigidbody* rigidbody);
    virtual ~RigidbodyMotionState() = default;
    
    /**
     * @brief Called by Bullet Physics to get world transform
     */
    void getWorldTransform(btTransform& worldTrans) const override;
    
    /**
     * @brief Called by Bullet Physics to set world transform
     */
    void setWorldTransform(const btTransform& worldTrans) override;
    
    /**
     * @brief Set position (for kinematic objects)
     */
    void SetPosition(const Math::Vector3d& position);
    
    /**
     * @brief Set rotation (for kinematic objects)
     */
    void SetRotation(const Math::Quaterniond& rotation);
    
    /**
     * @brief Get current position
     */
    Math::Vector3d GetPosition() const { return m_position; }
    
    /**
     * @brief Get current rotation
     */
    Math::Quaterniond GetRotation() const { return m_rotation; }
    
private:
    Rigidbody* m_rigidbody;
    Math::Vector3d m_position;
    Math::Quaterniond m_rotation;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
