#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Math.h"
#include <memory>
#include <cstdint>

// Forward declarations
class btRigidBody;
class btMotionState;
class btCollisionShape;

namespace Engine {
namespace Systems {
namespace Physics {

// Forward declarations
class PhysicsWorld;
class Collider;

/**
 * @brief Rigidbody constraints
 * 
 * Defines which axes are constrained (frozen).
 * Compatible with Unity's RigidbodyConstraints.
 */
enum class RigidbodyConstraints : uint32_t {
    None = 0,
    FreezePositionX = 1 << 0,
    FreezePositionY = 1 << 1,
    FreezePositionZ = 1 << 2,
    FreezePosition = FreezePositionX | FreezePositionY | FreezePositionZ,
    FreezeRotationX = 1 << 3,
    FreezeRotationY = 1 << 4,
    FreezeRotationZ = 1 << 5,
    FreezeRotation = FreezeRotationX | FreezeRotationY | FreezeRotationZ,
    FreezeAll = FreezePosition | FreezeRotation
};

/**
 * @brief Rigidbody interpolation mode
 * 
 * Determines how the rigidbody interpolates between physics updates.
 * Compatible with Unity's RigidbodyInterpolation.
 */
enum class RigidbodyInterpolation {
    None,      // No interpolation
    Interpolate, // Interpolate based on physics timestep
    Extrapolate  // Extrapolate based on velocity
};

/**
 * @brief Rigidbody collision detection mode
 * 
 * Determines collision detection quality.
 * Compatible with Unity's CollisionDetectionMode.
 */
enum class CollisionDetectionMode {
    Discrete,        // Standard discrete collision detection
    Continuous,      // Continuous collision detection
    ContinuousDynamic, // Continuous collision detection for dynamic objects
    ContinuousSpeculative // Speculative continuous collision detection
};

/**
 * @brief Force mode
 * 
 * Determines how forces are applied.
 * Compatible with Unity's ForceMode.
 */
enum class ForceMode {
    Force = 0,           // Add a continuous force to the rigidbody, using its mass
    Acceleration = 1,    // Add a continuous acceleration to the rigidbody, ignoring its mass
    Impulse = 2,         // Add an instant force impulse to the rigidbody, using its mass
    VelocityChange = 3   // Add an instant velocity change to the rigidbody, ignoring its mass
};

/**
 * @brief Rigidbody component
 * 
 * Unity-style rigidbody component that integrates with Bullet Physics.
 * Provides Unity-compatible API while using Bullet Physics internally.
 * 
 * Rules:
 * - Does not modify Transform mathematical model
 * - Synchronizes with Transform component for position/rotation
 * - Physics events are dispatched through MonoBehaviour callbacks
 */
class Rigidbody : public Engine::Component {
public:
    /**
     * @brief Constructor
     * @param physicsWorld The physics world this rigidbody belongs to
     */
    explicit Rigidbody(PhysicsWorld* physicsWorld);
    
    /**
     * @brief Destructor
     */
    ~Rigidbody();
    
    // Non-copyable
    Rigidbody(const Rigidbody&) = delete;
    Rigidbody& operator=(const Rigidbody&) = delete;
    
    /**
     * @brief Initialize the rigidbody
     * @param mass Mass in kilograms
     * @param position Initial position
     * @param rotation Initial rotation
     * @return true if initialization successful
     */
    bool Initialize(double mass, 
                   const Math::Vector3d& position, 
                   const Math::Quaterniond& rotation);
    
    /**
     * @brief Shutdown the rigidbody
     */
    void Shutdown();
    
    // ========== Position and Rotation ==========
    
    /**
     * @brief Get position
     * @return Current position
     */
    Math::Vector3d GetPosition() const;
    
    /**
     * @brief Set position
     * @param position New position
     */
    void SetPosition(const Math::Vector3d& position);
    
    /**
     * @brief Get rotation
     * @return Current rotation quaternion
     */
    Math::Quaterniond GetRotation() const;
    
    /**
     * @brief Set rotation
     * @param rotation New rotation quaternion
     */
    void SetRotation(const Math::Quaterniond& rotation);
    
    /**
     * @brief Get euler angles
     * @return Current euler angles in degrees
     */
    Math::Vector3d GetEulerAngles() const;
    
    /**
     * @brief Set euler angles
     * @param euler New euler angles in degrees
     */
    void SetEulerAngles(const Math::Vector3d& euler);
    
    // ========== Velocity ==========
    
    /**
     * @brief Get linear velocity
     * @return Current linear velocity
     */
    Math::Vector3d GetVelocity() const;
    
    /**
     * @brief Set linear velocity
     * @param velocity New linear velocity
     */
    void SetVelocity(const Math::Vector3d& velocity);
    
    /**
     * @brief Get angular velocity
     * @return Current angular velocity (radians per second)
     */
    Math::Vector3d GetAngularVelocity() const;
    
    /**
     * @brief Set angular velocity
     * @param velocity New angular velocity (radians per second)
     */
    void SetAngularVelocity(const Math::Vector3d& velocity);
    
    // ========== Forces ==========
    
    /**
     * @brief Add force
     * @param force Force vector
     * @param mode Force mode (default: Force)
     */
    void AddForce(const Math::Vector3d& force, ForceMode mode = ForceMode::Force);
    
    /**
     * @brief Add force at position
     * @param force Force vector
     * @param position Position to apply force at
     * @param mode Force mode (default: Force)
     */
    void AddForceAtPosition(const Math::Vector3d& force, 
                           const Math::Vector3d& position,
                           ForceMode mode = ForceMode::Force);
    
    /**
     * @brief Add relative force
     * @param force Force vector (relative to object)
     * @param mode Force mode (default: Force)
     */
    void AddRelativeForce(const Math::Vector3d& force, ForceMode mode = ForceMode::Force);
    
    /**
     * @brief Add torque
     * @param torque Torque vector
     * @param mode Force mode (default: Force)
     */
    void AddTorque(const Math::Vector3d& torque, ForceMode mode = ForceMode::Force);
    
    /**
     * @brief Add relative torque
     * @param torque Torque vector (relative to object)
     * @param mode Force mode (default: Force)
     */
    void AddRelativeTorque(const Math::Vector3d& torque, ForceMode mode = ForceMode::Force);
    
    /**
     * @brief Add explosion force
     * @param explosionForce Force magnitude
     * @param explosionPosition Position of explosion
     * @param explosionRadius Radius of explosion
     * @param upwardsModifier Upwards modifier (default: 0)
     * @param mode Force mode (default: Force)
     */
    void AddExplosionForce(double explosionForce,
                          const Math::Vector3d& explosionPosition,
                          double explosionRadius,
                          double upwardsModifier = 0.0,
                          ForceMode mode = ForceMode::Force);
    
    // ========== Properties ==========
    
    /**
     * @brief Get mass
     * @return Mass in kilograms
     */
    double GetMass() const;
    
    /**
     * @brief Set mass
     * @param mass Mass in kilograms
     */
    void SetMass(double mass);
    
    /**
     * @brief Get drag (linear damping)
     * @return Drag coefficient
     */
    double GetDrag() const;
    
    /**
     * @brief Set drag (linear damping)
     * @param drag Drag coefficient
     */
    void SetDrag(double drag);
    
    /**
     * @brief Get angular drag (angular damping)
     * @return Angular drag coefficient
     */
    double GetAngularDrag() const;
    
    /**
     * @brief Set angular drag (angular damping)
     * @param drag Angular drag coefficient
     */
    void SetAngularDrag(double drag);
    
    /**
     * @brief Get use gravity flag
     * @return true if affected by gravity
     */
    bool GetUseGravity() const;
    
    /**
     * @brief Set use gravity flag
     * @param useGravity true to be affected by gravity
     */
    void SetUseGravity(bool useGravity);
    
    /**
     * @brief Get is kinematic flag
     * @return true if kinematic
     */
    bool GetIsKinematic() const;
    
    /**
     * @brief Set is kinematic flag
     * @param isKinematic true to make kinematic
     */
    void SetIsKinematic(bool isKinematic);
    
    /**
     * @brief Get constraints
     * @return Current constraints
     */
    RigidbodyConstraints GetConstraints() const;
    
    /**
     * @brief Set constraints
     * @param constraints New constraints
     */
    void SetConstraints(RigidbodyConstraints constraints);
    
    /**
     * @brief Get interpolation mode
     * @return Current interpolation mode
     */
    RigidbodyInterpolation GetInterpolation() const;
    
    /**
     * @brief Set interpolation mode
     * @param interpolation New interpolation mode
     */
    void SetInterpolation(RigidbodyInterpolation interpolation);
    
    /**
     * @brief Get collision detection mode
     * @return Current collision detection mode
     */
    CollisionDetectionMode GetCollisionDetectionMode() const;
    
    /**
     * @brief Set collision detection mode
     * @param mode New collision detection mode
     */
    void SetCollisionDetectionMode(CollisionDetectionMode mode);
    
    /**
     * @brief Get sleep threshold
     * @return Sleep threshold
     */
    double GetSleepThreshold() const;
    
    /**
     * @brief Set sleep threshold
     * @param threshold Sleep threshold
     */
    void SetSleepThreshold(double threshold);
    
    /**
     * @brief Get is sleeping flag
     * @return true if sleeping
     */
    bool GetIsSleeping() const;
    
    /**
     * @brief Wake up the rigidbody
     */
    void WakeUp();
    
    /**
     * @brief Put the rigidbody to sleep
     */
    void Sleep();
    
    /**
     * @brief Get center of mass
     * @return Center of mass offset
     */
    Math::Vector3d GetCenterOfMass() const;
    
    /**
     * @brief Set center of mass
     * @param center Center of mass offset
     */
    void SetCenterOfMass(const Math::Vector3d& center);
    
    /**
     * @brief Get inertia tensor
     * @return Inertia tensor
     */
    Math::Vector3d GetInertiaTensor() const;
    
    /**
     * @brief Set inertia tensor
     * @param inertia Inertia tensor
     */
    void SetInertiaTensor(const Math::Vector3d& inertia);
    
    /**
     * @brief Reset center of mass and inertia tensor
     */
    void ResetCenterOfMass();
    
    /**
     * @brief Reset inertia tensor
     */
    void ResetInertiaTensor();
    
    /**
     * @brief Move position
     * @param position Target position
     */
    void MovePosition(const Math::Vector3d& position);
    
    /**
     * @brief Move rotation
     * @param rotation Target rotation
     */
    void MoveRotation(const Math::Quaterniond& rotation);
    
    /**
     * @brief Get the underlying Bullet rigidbody
     * @return Pointer to Bullet rigidbody (for advanced usage)
     */
    btRigidBody* GetBulletRigidBody() const { return m_rigidBody.get(); }
    
    /**
     * @brief Set associated collider
     * @param collider The collider associated with this rigidbody
     */
    void SetCollider(Collider* collider);
    
    /**
     * @brief Get associated collider
     * @return Associated collider (may be nullptr)
     */
    Collider* GetCollider() const { return m_collider; }
    
    /**
     * @brief Synchronize with Transform component
     * 
     * This should be called after physics step to update Transform.
     * The physics world will handle this automatically.
     */
    void SyncToTransform();
    
    /**
     * @brief Synchronize from Transform component
     * 
     * This should be called before physics step to sync from Transform.
     * The physics world will handle this automatically.
     */
    void SyncFromTransform();
    
    // Component lifecycle
    void Awake() override;
    void Start() override;
    void OnDestroy() override;
    
private:
    // Update Bullet rigidbody properties
    void UpdateBulletProperties();
    void UpdateConstraints();
    void UpdateCollisionShape();
    
    // Bullet Physics objects
    std::unique_ptr<btRigidBody> m_rigidBody;
    std::unique_ptr<btMotionState> m_motionState;
    std::unique_ptr<btCollisionShape> m_collisionShape;
    
    // Physics world reference
    PhysicsWorld* m_physicsWorld;
    
    // Properties
    double m_mass = 1.0;
    double m_drag = 0.0;
    double m_angularDrag = 0.05;
    bool m_useGravity = true;
    bool m_isKinematic = false;
    RigidbodyConstraints m_constraints = RigidbodyConstraints::None;
    RigidbodyInterpolation m_interpolation = RigidbodyInterpolation::None;
    CollisionDetectionMode m_collisionDetectionMode = CollisionDetectionMode::Discrete;
    double m_sleepThreshold = 0.005;
    Math::Vector3d m_centerOfMass = Math::Vector3d::zero;
    Math::Vector3d m_inertiaTensor = Math::Vector3d::zero;
    
    // Associated collider
    Collider* m_collider = nullptr;
    
    // Cached transform data
    Math::Vector3d m_position;
    Math::Quaterniond m_rotation;
    
    bool m_initialized = false;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
