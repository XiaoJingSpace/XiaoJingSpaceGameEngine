#pragma once

#include "Collider.h"

namespace Engine {
namespace Systems {
namespace Physics {

/**
 * @brief Capsule Collider Component
 * 
 * Unity-style CapsuleCollider component
 */
class CapsuleCollider : public Collider {
public:
    enum class Direction {
        X = 0,
        Y = 1,
        Z = 2
    };
    
    CapsuleCollider(PhysicsWorld* physicsWorld = nullptr);
    ~CapsuleCollider() override;
    
    /**
     * @brief Get radius
     */
    double GetRadius() const { return m_radius; }
    
    /**
     * @brief Set radius
     */
    void SetRadius(double radius);
    
    /**
     * @brief Get height
     */
    double GetHeight() const { return m_height; }
    
    /**
     * @brief Set height
     */
    void SetHeight(double height);
    
    /**
     * @brief Get direction
     */
    Direction GetDirection() const { return m_direction; }
    
    /**
     * @brief Set direction
     */
    void SetDirection(Direction direction);

protected:
    void OnDestroy() override;
    
    // Collider interface
    bool Initialize() override;
    btCollisionShape* CreateBulletShape() override;

private:
    double m_radius = 0.5;
    double m_height = 2.0;
    Direction m_direction = Direction::Y;
    std::unique_ptr<btCollisionShape> m_capsuleShape;  // btCapsuleShapeX/Y/Z
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
