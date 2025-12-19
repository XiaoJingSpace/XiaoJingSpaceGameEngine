#pragma once

#include "Collider.h"

namespace Engine {
namespace Systems {
namespace Physics {

/**
 * @brief Sphere Collider Component
 * 
 * Unity-style SphereCollider component
 */
class SphereCollider : public Collider {
public:
    SphereCollider(PhysicsWorld* physicsWorld = nullptr);
    ~SphereCollider() override;
    
    /**
     * @brief Get radius
     */
    double GetRadius() const { return m_radius; }
    
    /**
     * @brief Set radius
     */
    void SetRadius(double radius);

protected:
    void OnDestroy() override;
    
    // Collider interface
    bool Initialize() override;
    btCollisionShape* CreateBulletShape() override;

private:
    double m_radius = 0.5;
    std::unique_ptr<btSphereShape> m_sphereShape;  // btSphereShape
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
