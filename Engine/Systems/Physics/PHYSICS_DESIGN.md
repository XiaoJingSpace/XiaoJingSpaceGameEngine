# Physics System Design

## Overview

The Physics System provides Unity-style physics components integrated with Bullet Physics (double precision mode). It maintains compatibility with Unity's physics API while ensuring proper integration with the engine's Transform system and MonoBehaviour event system.

## Core Principles

1. **No Transform Modification**: The physics system does not modify the Transform mathematical model. It synchronizes with Transform but never directly modifies Transform's internal state.

2. **MonoBehaviour Event Integration**: All physics events (collisions, triggers) are dispatched through MonoBehaviour callbacks, matching Unity's event system exactly.

3. **Double Precision**: All physics calculations use double precision to match the engine's coordinate system.

4. **Component-Based**: All physics components inherit from `Engine::Component`, allowing them to be attached to GameObjects using the standard component system.

## Architecture

### PhysicsWorld

The `PhysicsWorld` class manages the Bullet Physics world and coordinates physics simulation.

**Key Responsibilities**:
- Initialize and manage Bullet Physics world (double precision mode)
- Step physics simulation with fixed timestep
- Manage Rigidbody and Collider lifecycle
- Detect collisions and dispatch events to MonoBehaviour callbacks
- Synchronize physics state with Transform components

**Key Methods**:
- `StepSimulation(double deltaTime)`: Steps physics simulation and synchronizes transforms
- `AddRigidbody(Rigidbody*)`: Registers a rigidbody with the physics world
- `RemoveRigidbody(Rigidbody*)`: Unregisters a rigidbody
- `AddCollider(Collider*)`: Registers a collider with the physics world
- `RemoveCollider(Collider*)`: Unregisters a collider
- `SetScene(Scene*)`: Sets scene reference for MonoBehaviour event dispatch

**Synchronization Flow**:
1. Before physics step: `SyncFromTransforms()` - Copy Transform position/rotation to physics
2. Physics step: Bullet Physics simulates
3. After physics step: `SyncToTransforms()` - Copy physics position/rotation to Transform

### Rigidbody

The `Rigidbody` class represents a Unity-style rigidbody component.

**Key Features**:
- Inherits from `Engine::Component` (Unity-style)
- Supports Unity's Rigidbody API (mass, drag, constraints, etc.)
- Synchronizes with Transform component
- Supports kinematic and dynamic modes
- Supports various force modes (Force, Acceleration, Impulse, VelocityChange)

**Key Methods**:
- `Initialize(mass, position, rotation)`: Initialize rigidbody with mass and transform
- `SyncToTransform()`: Copy physics state to Transform
- `SyncFromTransform()`: Copy Transform state to physics
- `AddForce(force, mode)`: Apply force using specified mode
- `AddTorque(torque, mode)`: Apply torque using specified mode
- `MovePosition(position)`: Move rigidbody to position (for kinematic)
- `MoveRotation(rotation)`: Rotate rigidbody (for kinematic)

**Lifecycle**:
- `Awake()`: Called when component is created
- `Start()`: Called before first physics update
- `OnDestroy()`: Called when component is destroyed

### Collider

The `Collider` class is the base class for all collider components.

**Key Features**:
- Inherits from `Engine::Component` (Unity-style)
- Supports trigger mode
- Supports physics materials (friction, bounciness)
- Synchronizes with Transform component
- Can be associated with a Rigidbody

**Key Methods**:
- `Initialize()`: Initialize collider (pure virtual, implemented by derived classes)
- `SetIsTrigger(bool)`: Enable/disable trigger mode
- `SetMaterial(PhysicsMaterial)`: Set physics material
- `SyncToTransform()`: Copy Transform state to physics
- `SyncFromTransform()`: Copy physics state to Transform

**Derived Classes** (to be implemented):
- `BoxCollider`: Box-shaped collider
- `SphereCollider`: Sphere-shaped collider
- `CapsuleCollider`: Capsule-shaped collider
- `MeshCollider`: Mesh-based collider

## Event System

### Collision Events

Physics events are dispatched to MonoBehaviour callbacks through the following flow:

1. **Physics Step**: `PhysicsWorld::StepSimulation()` processes collisions
2. **Event Detection**: `ProcessCollisions()` detects collision enter/stay/exit
3. **Event Dispatch**: `DispatchToMonoBehaviours()` finds MonoBehaviour components and calls:
   - `OnCollisionEnter(Collision)` - When collision starts
   - `OnCollisionStay(Collision)` - While collision continues
   - `OnCollisionExit(Collision)` - When collision ends
   - `OnTriggerEnter(Collider)` - When trigger enters
   - `OnTriggerStay(Collider)` - While trigger continues
   - `OnTriggerExit(Collider)` - When trigger exits

### Event Data

The `Collision` struct contains:
- `collider`: The collider that was hit
- `rigidbody`: The rigidbody of the hit object (if any)
- `relativeVelocity`: Relative velocity between objects
- `impulse`: Impulse applied at contact point
- `contactPoint`: Point of contact
- `contactNormal`: Normal of contact
- `contacts[]`: Array of contact points (up to 8)

## Integration with Scene

The PhysicsWorld is typically owned by a Scene:

```cpp
class Scene {
    PhysicsWorld* GetPhysicsWorld() { return m_physicsWorld.get(); }
    
private:
    std::unique_ptr<PhysicsWorld> m_physicsWorld;
};
```

When a Scene is created, it should:
1. Create a PhysicsWorld instance
2. Call `SetScene(this)` on the PhysicsWorld
3. Call `Initialize()` on the PhysicsWorld

When a Scene updates:
1. Call `PhysicsWorld::StepSimulation(deltaTime)` in FixedUpdate
2. The PhysicsWorld will automatically synchronize transforms and dispatch events

## Usage Example

```cpp
// Create GameObject with Rigidbody
GameObject* obj = scene->CreateGameObject("PhysicsObject");
Rigidbody* rb = obj->AddComponent<Rigidbody>();
rb->Initialize(1.0, Vector3d::zero, Quaterniond::identity);

// Add Collider
BoxCollider* collider = obj->AddComponent<BoxCollider>();
collider->SetSize(Vector3d(1, 1, 1));
collider->SetIsTrigger(false);

// Apply force
rb->AddForce(Vector3d(0, 10, 0), ForceMode::Impulse);

// In MonoBehaviour script:
void OnCollisionEnter(Collision collision) {
    // Handle collision
}
```

## Thread Safety

The physics system is **not thread-safe**. All physics operations must be performed on the main thread, typically during `FixedUpdate()`.

## Performance Considerations

1. **Fixed Timestep**: Use fixed timestep (typically 1/60s) for consistent physics
2. **Sleeping**: Rigidbodies automatically sleep when inactive to save CPU
3. **Collision Layers**: Use collision layers to reduce collision checks
4. **Shape Complexity**: Use simple shapes (box, sphere) when possible instead of mesh colliders

## Future Enhancements

- Joints and constraints
- Character controller
- Physics queries (Raycast, OverlapSphere, etc.)
- Physics materials with advanced properties
- Continuous collision detection optimization
- Multi-threaded physics (if needed)
