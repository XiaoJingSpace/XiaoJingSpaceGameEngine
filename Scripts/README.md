# C# Scripts Layer (Unity-Style Modular Development)

This directory contains the C# scripting layer that provides Unity-compatible API for game developers.

## Architecture

The C# scripts layer follows Unity's modular architecture pattern as seen in [UnityCsReference](https://github.com/Unity-Technologies/UnityCsReference).

### Structure

```
Scripts/
├── Engine/                    # Engine core bindings (Unity-style)
│   ├── Scripting/             # Core scripting system
│   │   ├── MonoBehaviour.cs  # MonoBehaviour base class
│   │   ├── Component.cs       # Component base class
│   │   ├── GameObject.cs      # GameObject class
│   │   ├── Object.cs          # Object base class
│   │   ├── Time.cs           # Time class
│   │   ├── Debug.cs          # Debug logging
│   │   ├── Coroutine.cs      # Coroutine system
│   │   └── LifecycleScheduler.cs  # Lifecycle management
│   ├── Math/                  # Math utilities (double precision)
│   │   ├── Vector3d.cs
│   │   ├── Quaterniond.cs
│   │   └── Matrix4x4d.cs
│   └── Runtime/              # Runtime systems
│       ├── Input.cs           # Input system
│       └── ...
├── Components/               # Component scripts (user-created)
│   ├── Transform.cs          # Transform component (if needed in C#)
│   └── ...
└── Runtime/                  # Runtime scripts (user-created)
    └── ...
```

## Unity Compatibility

The C# API is designed to be **100% compatible** with Unity's API, allowing developers to:

1. **Use Unity programming patterns** - All Unity conventions are followed
2. **Port Unity scripts** - Scripts written for Unity can be ported with minimal changes
3. **Leverage Unity knowledge** - Developers familiar with Unity can immediately start coding

### Core Classes (Unity-Compatible)

#### MonoBehaviour
- Complete lifecycle support (Awake, Start, Update, FixedUpdate, LateUpdate, OnDestroy, etc.)
- Component access methods (GetComponent, AddComponent, etc.)
- Coroutine support
- Physics event callbacks (OnCollisionEnter, OnTriggerEnter, etc.)

#### GameObject
- Unity-style API (Find, Instantiate, Destroy, etc.)
- Component management
- Hierarchy support (parent/child relationships)
- Active state management

#### Transform
- Double precision position, rotation, scale
- Unity-style transform methods (Translate, Rotate, LookAt, etc.)
- Hierarchy operations (SetParent, GetChild, etc.)

#### Component
- Base class for all components
- GameObject and Transform access
- Component query methods

#### Time
- Unity-compatible time properties (time, deltaTime, fixedTime, etc.)
- Time scale support
- Frame counting

## Module Organization (Unity Style)

Following Unity's modular architecture:

### 1. Core Modules (`Engine/`)
- **Scripting**: Core scripting infrastructure
- **Math**: Mathematical utilities (double precision)
- **Runtime**: Runtime systems (Time, Input, etc.)

### 2. Component Modules (`Components/`)
- User-created component scripts
- Follow Unity component patterns

### 3. Runtime Modules (`Runtime/`)
- User-created runtime scripts
- Game-specific logic

## Integration with C++ Engine

The C# layer communicates with the C++ engine through:

1. **P/Invoke** - Platform Invoke for calling C++ functions
2. **ScriptingBridge** - C++ bridge layer that manages C# lifecycle
3. **Native Bindings** - Direct bindings for performance-critical operations

## Development Guidelines

### Naming Conventions
- Follow Unity naming conventions (PascalCase for classes, camelCase for fields)
- Use Unity-style namespaces (`Engine`, `Engine.Math`, etc.)

### API Design
- Match Unity API exactly where possible
- Document differences from Unity when necessary
- Provide Unity-style documentation comments

### Module Boundaries
- Keep modules independent
- Use interfaces for cross-module communication
- Follow Unity's module organization patterns

## References

- [UnityCsReference](https://github.com/Unity-Technologies/UnityCsReference) - Unity C# source code reference
- [Unity Scripting API](https://docs.unity3d.com/ScriptReference/) - Unity official API documentation
