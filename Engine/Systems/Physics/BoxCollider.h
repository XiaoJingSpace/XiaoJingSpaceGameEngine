#pragma once

#include "Collider.h"
#include "../../Core/Math/Vector3d.h"

namespace Engine {
namespace Systems {
namespace Physics {

/**
 * @brief Box Collider Component
 * 
 * Unity-style BoxCollider component
 */
class BoxCollider : public Collider {
public:
    BoxCollider(PhysicsWorld* physicsWorld = nullptr);
    ~BoxCollider() override;
    
    /**
     * @brief Get size
     */
    Math::Vector3d GetSize() const { return m_size; }
    
    /**
     * @brief Set size
     */
    void SetSize(const Math::Vector3d& size);

protected:
    void OnDestroy() override;
    
    // Collider interface
    bool Initialize() override;
    btCollisionShape* CreateBulletShape() override;

private:
    Math::Vector3d m_size = Math::Vector3d(1.0, 1.0, 1.0);
    std::unique_ptr<btBoxShape> m_boxShape;  // btBoxShape
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
