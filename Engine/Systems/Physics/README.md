# Physics System

Unity-style physics system integrated with Bullet Physics 3 (double precision mode).

## Overview

The Physics System provides:
- **Rigidbody**: Unity-style rigidbody component
- **Collider**: Base class for collision shapes (Box, Sphere, Capsule, Mesh)
- **PhysicsWorld**: Manages physics simulation and event dispatch
- **MonoBehaviour Integration**: Physics events dispatched to C# MonoBehaviour callbacks

## Dependencies

- **Bullet Physics 3**: Required (see `ThirdParty/BULLET_SETUP.md`)
- **Engine Core**: ECS, GameObject, Component, Transform, Math

## Building

The physics system is automatically built when building the engine, provided Bullet Physics is set up correctly.

### Prerequisites

1. Set up Bullet Physics (see `ThirdParty/BULLET_SETUP.md`)
2. Ensure Bullet Physics is configured with double precision mode

### Build Steps

```bash
# Configure
cmake -B build -S .

# Build
cmake --build build

# Verify
# Check CMake output for:
# - "Found Bullet Physics at: ..."
# - "Bullet Physics configured with double precision mode"
# - "Physics system linked with Bullet Physics"
```

## Architecture

See `PHYSICS_DESIGN.md` for detailed architecture documentation.

## Key Components

### PhysicsWorld

Manages the Bullet Physics world and coordinates simulation.

```cpp
PhysicsWorld world;
world.Initialize();
world.SetScene(scene);  // For MonoBehaviour event dispatch
world.StepSimulation(deltaTime);
```

### Rigidbody

Unity-style rigidbody component.

```cpp
Rigidbody* rb = gameObject->AddComponent<Rigidbody>();
rb->Initialize(1.0, position, rotation);
rb->AddForce(Vector3d(0, 10, 0), ForceMode::Impulse);
```

### Collider

Base class for collision shapes.

```cpp
BoxCollider* collider = gameObject->AddComponent<BoxCollider>();
collider->SetSize(Vector3d(1, 1, 1));
collider->SetIsTrigger(false);
```

## Integration with Scene

The PhysicsWorld should be owned by a Scene:

```cpp
class Scene {
    PhysicsWorld* GetPhysicsWorld() { return m_physicsWorld.get(); }
    
private:
    std::unique_ptr<PhysicsWorld> m_physicsWorld;
};
```

## Event System

Physics events are automatically dispatched to MonoBehaviour callbacks:

- `OnCollisionEnter(Collision)`
- `OnCollisionStay(Collision)`
- `OnCollisionExit(Collision)`
- `OnTriggerEnter(Collider)`
- `OnTriggerStay(Collider)`
- `OnTriggerExit(Collider)`

## Double Precision

All physics calculations use double precision to match the engine's coordinate system. This is automatically configured when Bullet Physics is built.

## Thread Safety

The physics system is **not thread-safe**. All physics operations must be performed on the main thread, typically during `FixedUpdate()`.

## Future Work

- [ ] Implement PhysicsWorld.cpp
- [ ] Implement Rigidbody.cpp
- [ ] Implement Collider.cpp
- [ ] Implement BoxCollider, SphereCollider, CapsuleCollider
- [ ] Implement MeshCollider
- [ ] Implement PhysicsMaterial
- [ ] Implement Joints and Constraints
- [ ] Implement Character Controller
- [ ] Implement Physics Queries (Raycast, OverlapSphere, etc.)
- [ ] C# MonoBehaviour event binding

## References

- Bullet Physics Documentation: https://pybullet.org/Bullet/BulletFull/index.html
- Unity Physics API: https://docs.unity3d.com/ScriptReference/Physics.html
