#include "PhysicsWorld.h"
#include "Rigidbody.h"
#include "Collider.h"
#include "BulletUtils.h"
#include "PhysicsBindings.h"
#include "PhysicsEvents.h"
#include "../../Core/Scene/Scene.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "../../Application/Application.h"
#include <btBulletDynamicsCommon.h>
#include <algorithm>

namespace Engine {
namespace Systems {
namespace Physics {

PhysicsWorld::PhysicsWorld(const PhysicsWorldConfig& config)
    : m_config(config)
    , m_scene(nullptr)
    , m_initialized(false)
{
}

PhysicsWorld::~PhysicsWorld() {
    Shutdown();
}

bool PhysicsWorld::Initialize() {
    if (m_initialized) {
        return true;
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    // Create collision configuration
    m_collisionConfig = std::make_unique<btDefaultCollisionConfiguration>();
    
    // Create dispatcher
    m_dispatcher = std::make_unique<btCollisionDispatcher>(m_collisionConfig.get());
    
    // Create broadphase (using double precision if available)
    m_broadphase = std::make_unique<btDbvtBroadphase>();
    
    // Create constraint solver
    m_solver = std::make_unique<btSequentialImpulseConstraintSolver>();
    
    // Create dynamics world
    m_dynamicsWorld = std::make_unique<btDiscreteDynamicsWorld>(
        m_dispatcher.get(),
        m_broadphase.get(),
        m_solver.get(),
        m_collisionConfig.get()
    );
    
    // Set gravity
    m_dynamicsWorld->setGravity(BulletUtils::ToBullet(m_config.gravity));
    
    // Configure solver
    m_dynamicsWorld->getSolverInfo().m_numIterations = m_config.solverIterations;
    m_dynamicsWorld->getSolverInfo().m_splitImpulse = true;
    m_dynamicsWorld->getSolverInfo().m_splitImpulsePenetrationThreshold = -0.02;
    
    m_initialized = true;
    return true;
#else
    // Bullet Physics not available - create dummy world
    m_initialized = false;
    return false;
#endif
}

void PhysicsWorld::Shutdown() {
    if (!m_initialized) {
        return;
    }
    
    // Remove all rigidbodies and colliders
    while (!m_rigidbodies.empty()) {
        RemoveRigidbody(m_rigidbodies[0]);
    }
    while (!m_colliders.empty()) {
        RemoveCollider(m_colliders[0]);
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    // Clear Bullet Physics objects
    m_dynamicsWorld.reset();
    m_solver.reset();
    m_broadphase.reset();
    m_dispatcher.reset();
    m_collisionConfig.reset();
#endif
    
    m_initialized = false;
}

void PhysicsWorld::StepSimulation(double deltaTime) {
    if (!m_initialized) {
        return;
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    // Sync from transforms before physics step
    SyncFromTransforms();
    
    // Step physics simulation
    m_dynamicsWorld->stepSimulation(
        static_cast<btScalar>(deltaTime),
        m_config.maxSubSteps,
        static_cast<btScalar>(m_config.fixedTimeStep)
    );
    
    // Process collisions and dispatch events
    ProcessCollisions();
    DispatchCollisionEvents();
    
    // Dispatch queued events to C# scripts
    PhysicsEvents::GetInstance().DispatchEvents();
    
    // Sync to transforms after physics step
    SyncToTransforms();
#endif
}

void PhysicsWorld::SyncFromTransforms() {
    for (Rigidbody* rb : m_rigidbodies) {
        if (rb && rb->IsEnabled()) {
            rb->SyncFromTransform();
        }
    }
    
    for (Collider* collider : m_colliders) {
        if (collider && collider->GetEnabled()) {
            collider->SyncFromTransform();
        }
    }
}

void PhysicsWorld::SyncToTransforms() {
    for (Rigidbody* rb : m_rigidbodies) {
        if (rb && rb->IsEnabled()) {
            rb->SyncToTransform();
        }
    }
}

void PhysicsWorld::AddRigidbody(Rigidbody* rigidbody) {
    if (!rigidbody) {
        return;
    }
    
    // Check if already added
    auto it = std::find(m_rigidbodies.begin(), m_rigidbodies.end(), rigidbody);
    if (it != m_rigidbodies.end()) {
        return;
    }
    
    m_rigidbodies.push_back(rigidbody);
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_initialized && m_dynamicsWorld) {
        btRigidBody* bulletRb = rigidbody->GetBulletRigidBody();
        if (bulletRb) {
            m_dynamicsWorld->addRigidBody(bulletRb);
        }
    }
#endif
}

void PhysicsWorld::RemoveRigidbody(Rigidbody* rigidbody) {
    if (!rigidbody) {
        return;
    }
    
    auto it = std::find(m_rigidbodies.begin(), m_rigidbodies.end(), rigidbody);
    if (it == m_rigidbodies.end()) {
        return;
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_initialized && m_dynamicsWorld) {
        btRigidBody* bulletRb = rigidbody->GetBulletRigidBody();
        if (bulletRb) {
            m_dynamicsWorld->removeRigidBody(bulletRb);
        }
    }
#endif
    
    m_rigidbodies.erase(it);
}

void PhysicsWorld::AddCollider(Collider* collider) {
    if (!collider) {
        return;
    }
    
    // Check if already added
    auto it = std::find(m_colliders.begin(), m_colliders.end(), collider);
    if (it != m_colliders.end()) {
        return;
    }
    
    m_colliders.push_back(collider);
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_initialized && m_dynamicsWorld) {
        btCollisionObject* bulletObj = collider->GetBulletCollisionObject();
        if (bulletObj) {
            m_dynamicsWorld->addCollisionObject(bulletObj);
        }
    }
#endif
}

void PhysicsWorld::RemoveCollider(Collider* collider) {
    if (!collider) {
        return;
    }
    
    auto it = std::find(m_colliders.begin(), m_colliders.end(), collider);
    if (it == m_colliders.end()) {
        return;
    }
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_initialized && m_dynamicsWorld) {
        btCollisionObject* bulletObj = collider->GetBulletCollisionObject();
        if (bulletObj) {
            m_dynamicsWorld->removeCollisionObject(bulletObj);
        }
    }
#endif
    
    m_colliders.erase(it);
}

void PhysicsWorld::SetGravity(const Math::Vector3d& gravity) {
    m_config.gravity = gravity;
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (m_initialized && m_dynamicsWorld) {
        m_dynamicsWorld->setGravity(BulletUtils::ToBullet(gravity));
    }
#endif
}

Math::Vector3d PhysicsWorld::GetGravity() const {
    return m_config.gravity;
}

void PhysicsWorld::SetFixedTimeStep(double timeStep) {
    m_config.fixedTimeStep = timeStep;
}

double PhysicsWorld::GetFixedTimeStep() const {
    return m_config.fixedTimeStep;
}

void PhysicsWorld::SetScene(Scene* scene) {
    m_scene = scene;
}

bool PhysicsWorld::Raycast(const Math::Vector3d& origin, 
                          const Math::Vector3d& direction, 
                          double maxDistance,
                          Collision& hitInfo) const {
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_initialized || !m_dynamicsWorld) {
        return false;
    }
    
    btVector3 rayFrom = BulletUtils::ToBullet(origin);
    btVector3 rayTo = BulletUtils::ToBullet(origin + direction.normalized() * maxDistance);
    
    btCollisionWorld::ClosestRayResultCallback rayCallback(rayFrom, rayTo);
    m_dynamicsWorld->rayTest(rayFrom, rayTo, rayCallback);
    
    if (rayCallback.hasHit()) {
        // Extract hit information
        hitInfo.contactPoint = BulletUtils::FromBullet(rayCallback.m_hitPointWorld);
        hitInfo.contactNormal = BulletUtils::FromBullet(rayCallback.m_hitNormalWorld);
        hitInfo.contactCount = 1;
        
        // Try to find the collider from the hit object
        btCollisionObject* hitObj = const_cast<btCollisionObject*>(rayCallback.m_collisionObject);
        if (hitObj) {
            // The user pointer should be set to the Collider* when creating the collision object
            void* userPtr = hitObj->getUserPointer();
            if (userPtr) {
                hitInfo.collider = static_cast<Collider*>(userPtr);
                hitInfo.rigidbody = hitInfo.collider->GetAttachedRigidbody();
            }
        }
        
        return true;
    }
#endif
    
    return false;
}

int PhysicsWorld::RaycastAll(const Math::Vector3d& origin,
                             const Math::Vector3d& direction,
                             double maxDistance,
                             std::vector<Collision>& hits) const {
    hits.clear();
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_initialized || !m_dynamicsWorld) {
        return 0;
    }
    
    btVector3 rayFrom = BulletUtils::ToBullet(origin);
    btVector3 rayTo = BulletUtils::ToBullet(origin + direction.normalized() * maxDistance);
    
    btCollisionWorld::AllHitsRayResultCallback rayCallback(rayFrom, rayTo);
    m_dynamicsWorld->rayTest(rayFrom, rayTo, rayCallback);
    
    hits.reserve(rayCallback.m_hitPointWorld.size());
    
    for (size_t i = 0; i < rayCallback.m_hitPointWorld.size(); ++i) {
        Collision collision;
        collision.contactPoint = BulletUtils::FromBullet(rayCallback.m_hitPointWorld[i]);
        collision.contactNormal = BulletUtils::FromBullet(rayCallback.m_hitNormalWorld[i]);
        collision.contactCount = 1;
        
        btCollisionObject* hitObj = const_cast<btCollisionObject*>(rayCallback.m_collisionObjects[i]);
        if (hitObj) {
            void* userPtr = hitObj->getUserPointer();
            if (userPtr) {
                collision.collider = static_cast<Collider*>(userPtr);
                collision.rigidbody = collision.collider->GetAttachedRigidbody();
            }
        }
        
        hits.push_back(collision);
    }
    
    return static_cast<int>(hits.size());
#endif
    
    return 0;
}

void PhysicsWorld::ProcessCollisions() {
    // This will be called after physics step to detect collision events
    // Implementation will track active collisions and detect enter/stay/exit events
    
#ifdef BULLET_PHYSICS_AVAILABLE
    if (!m_initialized || !m_dynamicsWorld) {
        return;
    }
    
    // Get number of manifolds (contact points)
    int numManifolds = m_dynamicsWorld->getDispatcher()->getNumManifolds();
    
    std::vector<CollisionPair> currentCollisions;
    std::vector<CollisionPair> currentTriggers;
    
    for (int i = 0; i < numManifolds; ++i) {
        btPersistentManifold* manifold = m_dynamicsWorld->getDispatcher()->getManifoldByIndexInternal(i);
        
        if (manifold->getNumContacts() == 0) {
            continue;
        }
        
        const btCollisionObject* objA = static_cast<const btCollisionObject*>(manifold->getBody0());
        const btCollisionObject* objB = static_cast<const btCollisionObject*>(manifold->getBody1());
        
        Collider* colliderA = static_cast<Collider*>(objA->getUserPointer());
        Collider* colliderB = static_cast<Collider*>(objB->getUserPointer());
        
        if (!colliderA || !colliderB) {
            continue;
        }
        
        CollisionPair pair;
        pair.colliderA = colliderA;
        pair.colliderB = colliderB;
        
        bool isTrigger = colliderA->GetIsTrigger() || colliderB->GetIsTrigger();
        
        if (isTrigger) {
            currentTriggers.push_back(pair);
        } else {
            currentCollisions.push_back(pair);
        }
    }
    
    // Detect enter/stay/exit events
    // Enter: in current but not in previous
    // Stay: in both current and previous
    // Exit: in previous but not in current
    
    // Process collisions
    for (const auto& pair : currentCollisions) {
        auto it = std::find(m_activeCollisions.begin(), m_activeCollisions.end(), pair);
        if (it == m_activeCollisions.end()) {
            // Enter event
            Collision collision;
            collision.collider = pair.colliderB;
            collision.rigidbody = pair.colliderB->GetAttachedRigidbody();
            DispatchToMonoBehaviours(pair.colliderA, pair.colliderB, collision, false, 0);
        } else {
            // Stay event
            Collision collision;
            collision.collider = pair.colliderB;
            collision.rigidbody = pair.colliderB->GetAttachedRigidbody();
            DispatchToMonoBehaviours(pair.colliderA, pair.colliderB, collision, false, 1);
        }
    }
    
    // Exit events
    for (const auto& pair : m_activeCollisions) {
        auto it = std::find(currentCollisions.begin(), currentCollisions.end(), pair);
        if (it == currentCollisions.end()) {
            // Exit event
            Collision collision;
            collision.collider = pair.colliderB;
            collision.rigidbody = pair.colliderB->GetAttachedRigidbody();
            DispatchToMonoBehaviours(pair.colliderA, pair.colliderB, collision, false, 2);
        }
    }
    
    // Update active collisions
    m_activeCollisions = currentCollisions;
    
    // Process triggers (similar logic)
    for (const auto& pair : currentTriggers) {
        auto it = std::find(m_activeTriggers.begin(), m_activeTriggers.end(), pair);
        if (it == m_activeTriggers.end()) {
            // Enter event
            Collision collision;
            collision.collider = pair.colliderB;
            collision.rigidbody = pair.colliderB->GetAttachedRigidbody();
            DispatchToMonoBehaviours(pair.colliderA, pair.colliderB, collision, true, 0);
        } else {
            // Stay event
            Collision collision;
            collision.collider = pair.colliderB;
            collision.rigidbody = pair.colliderB->GetAttachedRigidbody();
            DispatchToMonoBehaviours(pair.colliderA, pair.colliderB, collision, true, 1);
        }
    }
    
    for (const auto& pair : m_activeTriggers) {
        auto it = std::find(currentTriggers.begin(), currentTriggers.end(), pair);
        if (it == currentTriggers.end()) {
            // Exit event
            Collision collision;
            collision.collider = pair.colliderB;
            collision.rigidbody = pair.colliderB->GetAttachedRigidbody();
            DispatchToMonoBehaviours(pair.colliderA, pair.colliderB, collision, true, 2);
        }
    }
    
    m_activeTriggers = currentTriggers;
#endif
}

void PhysicsWorld::DispatchCollisionEvents() {
    // This is called after ProcessCollisions
    // Events are already dispatched in ProcessCollisions
}

void PhysicsWorld::DispatchToMonoBehaviours(Collider* colliderA, Collider* colliderB, 
                                            const Collision& collision, bool isTrigger, int eventType) {
    if (!colliderA || !colliderB) {
        return;
    }
    
    // Queue event for later dispatch (at end of frame)
    PhysicsEventType type;
    if (isTrigger) {
        switch (eventType) {
            case 0: type = PhysicsEventType::TriggerEnter; break;
            case 1: type = PhysicsEventType::TriggerStay; break;
            case 2: type = PhysicsEventType::TriggerExit; break;
            default: return;
        }
    } else {
        switch (eventType) {
            case 0: type = PhysicsEventType::CollisionEnter; break;
            case 1: type = PhysicsEventType::CollisionStay; break;
            case 2: type = PhysicsEventType::CollisionExit; break;
            default: return;
        }
    }
    
    PhysicsEvents::GetInstance().QueueEvent(type, colliderA, colliderB, collision, isTrigger);
}

PhysicsWorld& PhysicsWorld::GetInstance() {
    // Try to get from Application
    try {
        Application* app = &Application::Get();
        if (app) {
            PhysicsWorld* world = app->GetPhysicsWorld();
            if (world) {
                return *world;
            }
        }
    } catch (...) {
        // Application not available, fall through to default
    }
    
    // Fallback: create default instance
    static PhysicsWorldConfig defaultConfig;
    static PhysicsWorld defaultWorld(defaultConfig);
    if (!defaultWorld.IsInitialized()) {
        defaultWorld.Initialize();
    }
    return defaultWorld;
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
