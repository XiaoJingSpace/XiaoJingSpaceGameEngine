#pragma once

#include "../../Core/Math/Math.h"
#include <memory>
#include <vector>
#include <functional>

// Forward declarations for Bullet Physics
class btDiscreteDynamicsWorld;
class btBroadphaseInterface;
class btCollisionConfiguration;
class btDispatcher;
class btConstraintSolver;
class btRigidBody;
class btCollisionShape;

namespace Engine {
    class Scene;
}

namespace Engine {
namespace Systems {
namespace Physics {

// Forward declarations
class Rigidbody;
class Collider;
class Collision;

/**
 * @brief Physics world configuration
 * 
 * Configures Bullet Physics world with double precision support.
 */
struct PhysicsWorldConfig {
    Math::Vector3d gravity = Math::Vector3d(0.0, -9.81, 0.0);  // Default gravity
    double fixedTimeStep = 1.0 / 60.0;  // Default 60 FPS
    int maxSubSteps = 10;  // Maximum substeps per frame
    bool enableDoublePrecision = true;  // Use double precision mode
    
    // Collision detection settings
    bool enableContinuousCollisionDetection = false;
    double contactBreakingThreshold = 0.02;
    
    // Performance settings
    int solverIterations = 10;
    int solverIslandSplitThreshold = 128;
};

/**
 * @brief Collision event data
 * 
 * Contains information about a collision event.
 * Compatible with Unity's Collision and Collider APIs.
 */
struct Collision {
    Collider* collider = nullptr;  // The collider that was hit
    Rigidbody* rigidbody = nullptr;  // The rigidbody of the hit object (if any)
    Math::Vector3d relativeVelocity;  // Relative velocity of the two objects
    Math::Vector3d impulse;  // The impulse applied at the contact point
    Math::Vector3d contactPoint;  // The point of contact
    Math::Vector3d contactNormal;  // The normal of the contact
    int contactCount = 0;  // Number of contact points
    
    // Contact points (up to 8 points)
    struct ContactPoint {
        Math::Vector3d point;
        Math::Vector3d normal;
        double separation;
    };
    ContactPoint contacts[8];
};

/**
 * @brief Physics world manager
 * 
 * Manages the Bullet Physics world and coordinates physics simulation.
 * Provides Unity-style physics API while using Bullet Physics internally.
 * 
 * Rules:
 * - Uses double precision mode for Bullet Physics
 * - Does not modify Transform mathematical model
 * - Physics events are dispatched to MonoBehaviour callbacks
 */
class PhysicsWorld {
public:
    /**
     * @brief Constructor
     * @param config Physics world configuration
     */
    explicit PhysicsWorld(const PhysicsWorldConfig& config = PhysicsWorldConfig());
    
    /**
     * @brief Destructor
     */
    ~PhysicsWorld();
    
    // Non-copyable
    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;
    
    /**
     * @brief Initialize the physics world
     * @return true if initialization successful
     */
    bool Initialize();
    
    /**
     * @brief Shutdown the physics world
     */
    void Shutdown();
    
    /**
     * @brief Step physics simulation
     * @param deltaTime Time step (in seconds)
     * 
     * This should be called every frame with a fixed timestep for consistent physics.
     * After stepping, synchronizes Rigidbody positions/rotations to Transform components.
     */
    void StepSimulation(double deltaTime);
    
    /**
     * @brief Synchronize all rigidbodies from Transform components
     * 
     * Call this before physics step to sync Transform changes to physics.
     * Typically called automatically by StepSimulation.
     */
    void SyncFromTransforms();
    
    /**
     * @brief Synchronize all rigidbodies to Transform components
     * 
     * Call this after physics step to sync physics changes to Transform.
     * Typically called automatically by StepSimulation.
     */
    void SyncToTransforms();
    
    /**
     * @brief Add a rigidbody to the physics world
     * @param rigidbody The rigidbody to add
     */
    void AddRigidbody(Rigidbody* rigidbody);
    
    /**
     * @brief Remove a rigidbody from the physics world
     * @param rigidbody The rigidbody to remove
     */
    void RemoveRigidbody(Rigidbody* rigidbody);
    
    /**
     * @brief Add a collider to the physics world
     * @param collider The collider to add
     */
    void AddCollider(Collider* collider);
    
    /**
     * @brief Remove a collider from the physics world
     * @param collider The collider to remove
     */
    void RemoveCollider(Collider* collider);
    
    /**
     * @brief Set gravity
     * @param gravity Gravity vector
     */
    void SetGravity(const Math::Vector3d& gravity);
    
    /**
     * @brief Get gravity
     * @return Gravity vector
     */
    Math::Vector3d GetGravity() const;
    
    /**
     * @brief Set fixed timestep
     * @param timeStep Fixed timestep in seconds
     */
    void SetFixedTimeStep(double timeStep);
    
    /**
     * @brief Get fixed timestep
     * @return Fixed timestep in seconds
     */
    double GetFixedTimeStep() const;
    
    /**
     * @brief Raycast into the physics world
     * @param origin Ray origin
     * @param direction Ray direction (normalized)
     * @param maxDistance Maximum ray distance
     * @param hitInfo Output hit information
     * @return true if hit something
     */
    bool Raycast(const Math::Vector3d& origin, 
                 const Math::Vector3d& direction, 
                 double maxDistance,
                 Collision& hitInfo) const;
    
    /**
     * @brief Raycast all objects in the physics world
     * @param origin Ray origin
     * @param direction Ray direction (normalized)
     * @param maxDistance Maximum ray distance
     * @param hits Output array of hit information
     * @return Number of hits
     */
    int RaycastAll(const Math::Vector3d& origin,
                   const Math::Vector3d& direction,
                   double maxDistance,
                   std::vector<Collision>& hits) const;
    
    /**
     * @brief Get the underlying Bullet dynamics world
     * @return Pointer to Bullet dynamics world (for advanced usage)
     */
    btDiscreteDynamicsWorld* GetBulletWorld() const { return m_dynamicsWorld.get(); }
    
    /**
     * @brief Set scene reference for MonoBehaviour event dispatch
     * 
     * The physics world will use this scene to dispatch physics events
     * to MonoBehaviour callbacks (OnCollisionEnter, OnTriggerEnter, etc.)
     * @param scene Scene reference (can be nullptr)
     */
    void SetScene(class Scene* scene);
    
    /**
     * @brief Get scene reference
     * @return Scene reference (may be nullptr)
     */
    class Scene* GetScene() const { return m_scene; }
    
    /**
     * @brief Get singleton instance
     * @return Reference to singleton PhysicsWorld instance
     */
    static PhysicsWorld& GetInstance();
    
    /**
     * @brief Check if physics world is initialized
     * @return true if initialized
     */
    bool IsInitialized() const { return m_initialized; }
    
    /**
     * @brief Get Bullet dynamics world
     * @return Pointer to Bullet dynamics world
     */
    btDiscreteDynamicsWorld* GetDynamicsWorld() const { return m_dynamicsWorld.get(); }
    
private:
    // Internal collision detection and event dispatch
    void ProcessCollisions();
    void DispatchCollisionEvents();
    
    /**
     * @brief Dispatch collision event to MonoBehaviour callbacks
     * 
     * Finds all MonoBehaviour components on the GameObject and calls
     * the appropriate physics event method (OnCollisionEnter, etc.)
     * @param colliderA First collider
     * @param colliderB Second collider
     * @param collision Collision data
     * @param isTrigger Whether this is a trigger event
     * @param eventType Event type: 0=Enter, 1=Stay, 2=Exit
     */
    void DispatchToMonoBehaviours(Collider* colliderA, Collider* colliderB, 
                                  const Collision& collision, bool isTrigger, int eventType);
    
    // Bullet Physics objects (using unique_ptr for RAII)
    std::unique_ptr<btBroadphaseInterface> m_broadphase;
    std::unique_ptr<btCollisionConfiguration> m_collisionConfig;
    std::unique_ptr<btDispatcher> m_dispatcher;
    std::unique_ptr<btConstraintSolver> m_solver;
    std::unique_ptr<btDiscreteDynamicsWorld> m_dynamicsWorld;
    
    // Configuration
    PhysicsWorldConfig m_config;
    
    // Scene reference for MonoBehaviour event dispatch
    class Scene* m_scene = nullptr;
    
    // Registered rigidbodies and colliders
    std::vector<Rigidbody*> m_rigidbodies;
    std::vector<Collider*> m_colliders;
    
    // Collision tracking for stay/exit events
    struct CollisionPair {
        Collider* colliderA;
        Collider* colliderB;
        bool operator==(const CollisionPair& other) const {
            return (colliderA == other.colliderA && colliderB == other.colliderB) ||
                   (colliderA == other.colliderB && colliderB == other.colliderA);
        }
    };
    std::vector<CollisionPair> m_activeCollisions;
    std::vector<CollisionPair> m_activeTriggers;
    
    bool m_initialized = false;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
