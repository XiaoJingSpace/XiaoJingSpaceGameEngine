#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Math.h"
#include <memory>

// Forward declarations for Bullet Physics
class btCollisionShape;
class btCollisionObject;

namespace Engine {
namespace Systems {
namespace Physics {

// Forward declarations
class PhysicsWorld;
class Rigidbody;

/**
 * @brief Physics material
 * 
 * Defines physical properties for collision interactions.
 * Compatible with Unity's PhysicMaterial.
 */
struct PhysicsMaterial {
    double friction = 0.6;           // Friction coefficient
    double bounciness = 0.0;        // Restitution (bounciness)
    double frictionCombine = 0;      // How to combine friction (Average = 0, Minimum = 1, Maximum = 2, Multiply = 3)
    double bounceCombine = 0;       // How to combine bounciness (Average = 0, Minimum = 1, Maximum = 2, Multiply = 3)
    
    // Static friction (for Bullet Physics)
    double staticFriction = 0.6;
    double dynamicFriction = 0.6;
    double restitution = 0.0;
};

/**
 * @brief Base collider component
 * 
 * Unity-style collider component that integrates with Bullet Physics.
 * Provides Unity-compatible API while using Bullet Physics internally.
 * 
 * Rules:
 * - Does not modify Transform mathematical model
 * - Synchronizes with Transform component for position/rotation
 * - Physics events are dispatched through MonoBehaviour callbacks
 */
class Collider : public Engine::Component {
public:
    /**
     * @brief Constructor
     * @param physicsWorld The physics world this collider belongs to
     */
    explicit Collider(PhysicsWorld* physicsWorld);
    
    /**
     * @brief Destructor
     */
    virtual ~Collider();
    
    // Non-copyable
    Collider(const Collider&) = delete;
    Collider& operator=(const Collider&) = delete;
    
    /**
     * @brief Initialize the collider
     * @return true if initialization successful
     */
    virtual bool Initialize() = 0;
    
    /**
     * @brief Shutdown the collider
     */
    virtual void Shutdown();
    
    // ========== Properties ==========
    
    /**
     * @brief Get enabled state
     * @return true if enabled
     */
    bool GetEnabled() const { return m_enabled; }
    
    /**
     * @brief Set enabled state
     * @param enabled New enabled state
     */
    void SetEnabled(bool enabled);
    
    /**
     * @brief Get is trigger flag
     * @return true if trigger
     */
    bool GetIsTrigger() const { return m_isTrigger; }
    
    /**
     * @brief Set is trigger flag
     * @param isTrigger true to make trigger
     */
    void SetIsTrigger(bool isTrigger);
    
    /**
     * @brief Get physics material
     * @return Physics material
     */
    const PhysicsMaterial& GetMaterial() const { return m_material; }
    
    /**
     * @brief Set physics material
     * @param material New physics material
     */
    void SetMaterial(const PhysicsMaterial& material);
    
    /**
     * @brief Get contact offset
     * @return Contact offset
     */
    double GetContactOffset() const { return m_contactOffset; }
    
    /**
     * @brief Set contact offset
     * @param offset Contact offset
     */
    void SetContactOffset(double offset);
    
    /**
     * @brief Get center offset
     * @return Center offset relative to Transform
     */
    Math::Vector3d GetCenter() const { return m_center; }
    
    /**
     * @brief Set center offset
     * @param center Center offset relative to Transform
     */
    void SetCenter(const Math::Vector3d& center);
    
    /**
     * @brief Get associated rigidbody
     * @return Associated rigidbody (may be nullptr)
     */
    Rigidbody* GetRigidbody() const { return m_rigidbody; }
    
    /**
     * @brief Set associated rigidbody
     * @param rigidbody The rigidbody associated with this collider
     */
    void SetRigidbody(Rigidbody* rigidbody);
    
    /**
     * @brief Get attached rigidbody (from same GameObject)
     * @return Attached rigidbody (may be nullptr)
     */
    Rigidbody* GetAttachedRigidbody() const;
    
    /**
     * @brief Get the underlying Bullet collision object
     * @return Pointer to Bullet collision object (for advanced usage)
     */
    btCollisionObject* GetBulletCollisionObject() const { return m_collisionObject.get(); }
    
    /**
     * @brief Get the underlying Bullet collision shape
     * @return Pointer to Bullet collision shape (for advanced usage)
     */
    btCollisionShape* GetBulletCollisionShape() const;
    
    /**
     * @brief Synchronize with Transform component
     * 
     * This should be called after Transform changes to update physics.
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
    void OnDestroy() override;
    
protected:
    /**
     * @brief Create Bullet collision shape
     * 
     * Derived classes must implement this to create their specific shape.
     * @return Pointer to Bullet collision shape
     */
    virtual btCollisionShape* CreateBulletShape() = 0;
    
    /**
     * @brief Update Bullet collision shape
     * 
     * Called when shape properties change.
     */
    virtual void UpdateBulletShape();
    
    /**
     * @brief Update Bullet collision object properties
     */
    void UpdateBulletProperties();
    
    // Bullet Physics objects
    std::unique_ptr<btCollisionObject> m_collisionObject;
    
    // Physics world reference
    PhysicsWorld* m_physicsWorld;
    
    // Properties
    bool m_enabled = true;
    bool m_isTrigger = false;
    PhysicsMaterial m_material;
    double m_contactOffset = 0.02;
    Math::Vector3d m_center = Math::Vector3d::zero;
    
    // Associated rigidbody
    Rigidbody* m_rigidbody = nullptr;
    
    // Cached transform data
    Math::Vector3d m_position;
    Math::Quaterniond m_rotation;
    
    bool m_initialized = false;
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
