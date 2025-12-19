#include "MeshCollider.h"
#include "PhysicsWorld.h"
#include "BulletUtils.h"
#include "../../Asset/MeshAsset.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include <btBulletCollisionCommon.h>
#include <btBulletDynamicsCommon.h>

namespace Engine {
namespace Systems {
namespace Physics {

MeshCollider::MeshCollider(PhysicsWorld* physicsWorld) 
    : Collider(physicsWorld) {
}

MeshCollider::~MeshCollider() {
    OnDestroy();
}

void MeshCollider::SetMesh(Asset::MeshAsset* mesh) {
    m_mesh = mesh;
    UpdateBulletShape();
}

bool MeshCollider::Initialize() {
    if (m_initialized) {
        return true;
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_mesh) {
        return false;
    }
    
    // Create collision shape
    btCollisionShape* shape = CreateBulletShape();
    if (!shape) {
        return false;
    }
    
    // Create collision object
    m_collisionObject = std::make_unique<btCollisionObject>();
    m_collisionObject->setCollisionShape(shape);
    
    // Set user pointer to this collider
    m_collisionObject->setUserPointer(this);
    
    // Sync transform
    SyncToTransform();
    
    // Update properties
    UpdateBulletProperties();
    
    // Add to physics world
    if (m_physicsWorld) {
        m_physicsWorld->AddCollider(this);
    }
    
    m_initialized = true;
    return true;
#else
    return false;
#endif
}

btCollisionShape* MeshCollider::CreateBulletShape() {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_mesh) {
        return nullptr;
    }
    
    // Get mesh data
    const auto& vertices = m_mesh->GetVertices();
    const auto& indices = m_mesh->GetIndices();
    
    if (vertices.empty() || indices.empty()) {
        return nullptr;
    }
    
    // Clear existing shapes before creating new ones
    m_meshShape.reset();
    m_triangleMesh.reset();
    
    if (m_convex) {
        // Create convex hull shape
        auto convexShape = std::make_unique<btConvexHullShape>();
        
        // Add vertices to convex hull
        for (size_t i = 0; i < vertices.size(); ++i) {
            const auto& v = vertices[i];
            btVector3 vertex(static_cast<btScalar>(v.x), static_cast<btScalar>(v.y), static_cast<btScalar>(v.z));
            convexShape->addPoint(vertex);
        }
        
        // Optimize convex hull
        convexShape->optimizeConvexHull();
        
        m_meshShape = std::move(convexShape);
    } else {
        // Create triangle mesh shape
        m_triangleMesh = std::make_unique<btTriangleMesh>();
        
        // Add triangles from mesh
        for (size_t i = 0; i < indices.size(); i += 3) {
            if (i + 2 >= indices.size()) {
                break;
            }
            
            size_t idx0 = indices[i];
            size_t idx1 = indices[i + 1];
            size_t idx2 = indices[i + 2];
            
            if (idx0 >= vertices.size() || idx1 >= vertices.size() || idx2 >= vertices.size()) {
                continue;
            }
            
            const auto& v0 = vertices[idx0];
            const auto& v1 = vertices[idx1];
            const auto& v2 = vertices[idx2];
            
            btVector3 vertex0(static_cast<btScalar>(v0.x), static_cast<btScalar>(v0.y), static_cast<btScalar>(v0.z));
            btVector3 vertex1(static_cast<btScalar>(v1.x), static_cast<btScalar>(v1.y), static_cast<btScalar>(v1.z));
            btVector3 vertex2(static_cast<btScalar>(v2.x), static_cast<btScalar>(v2.y), static_cast<btScalar>(v2.z));
            
            m_triangleMesh->addTriangle(vertex0, vertex1, vertex2);
        }
        
        // Create BVH triangle mesh shape
        // Note: btBvhTriangleMeshShape holds a pointer to btTriangleMesh but doesn't own it
        // We need to ensure m_triangleMesh outlives m_meshShape
        auto meshShape = std::make_unique<btBvhTriangleMeshShape>(m_triangleMesh.get(), true);
        m_meshShape = std::move(meshShape);
    }
    
    return m_meshShape.get();
#else
    return nullptr;
#endif
}

void MeshCollider::OnDestroy() {
    m_meshShape.reset();
    m_triangleMesh.reset();
    Collider::OnDestroy();
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
