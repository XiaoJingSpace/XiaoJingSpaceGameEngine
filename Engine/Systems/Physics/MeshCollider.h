#pragma once

#include "Collider.h"
#include <memory>

namespace Engine {
namespace Asset {
    class MeshAsset;
}

namespace Systems {
namespace Physics {

/**
 * @brief Mesh Collider Component
 * 
 * Unity-style MeshCollider component
 */
class MeshCollider : public Collider {
public:
    MeshCollider(PhysicsWorld* physicsWorld = nullptr);
    ~MeshCollider() override;
    
    /**
     * @brief Set mesh asset
     */
    void SetMesh(Asset::MeshAsset* mesh);
    
    /**
     * @brief Get mesh asset
     */
    Asset::MeshAsset* GetMesh() const { return m_mesh; }
    
    /**
     * @brief Set convex (for dynamic objects)
     */
    void SetConvex(bool convex) { m_convex = convex; }
    bool IsConvex() const { return m_convex; }

protected:
    void OnDestroy() override;
    
    // Collider interface
    bool Initialize() override;
    btCollisionShape* CreateBulletShape() override;

private:
    Asset::MeshAsset* m_mesh = nullptr;
    bool m_convex = false;
    std::unique_ptr<btCollisionShape> m_meshShape;  // btBvhTriangleMeshShape or btConvexHullShape
    std::unique_ptr<btTriangleMesh> m_triangleMesh;  // For triangle mesh shape
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
