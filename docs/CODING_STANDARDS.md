# Coding Standards

This document outlines the coding standards and style guidelines for XiaoJingSpaceGameEngine.

## General Principles

- **Consistency**: Follow existing code style in the project
- **Clarity**: Write code that is easy to understand and maintain
- **Unity Compatibility**: C# API should match Unity's API where applicable
- **Double Precision**: Use `double` for math operations in C++ (single precision `float` in C# for Unity compatibility)

## C++ Coding Standards

### Code Style

- **Standard**: C++17
- **Indentation**: 4 spaces (no tabs)
- **Line Length**: Prefer lines under 120 characters
- **Header Guards**: Use `#pragma once`

### Naming Conventions

- **Classes**: PascalCase (`Vector3d`, `GameObject`)
- **Functions**: camelCase (`magnitude()`, `normalize()`)
- **Variables**: camelCase (`position`, `rotation`)
- **Constants**: UPPER_SNAKE_CASE or static const members
- **Private Members**: camelCase (no prefix needed)
- **Namespaces**: PascalCase (`Engine::Math`, `Engine::Core`)

### Example

```cpp
namespace Engine {
namespace Math {

struct Vector3d {
    double x, y, z;
    
    Vector3d() : x(0.0), y(0.0), z(0.0) {}
    
    double magnitude() const {
        return std::sqrt(x * x + y * y + z * z);
    }
    
    Vector3d normalized() const {
        double mag = magnitude();
        if (mag > 1e-9) {
            return *this / mag;
        }
        return Vector3d::zero;
    }
};

} // namespace Math
} // namespace Engine
```

### File Organization

- **Headers**: `.h` extension
- **Implementation**: `.cpp` extension
- **One class per file** (when possible)
- **Include order**:
  1. Corresponding header
  2. System headers (`<iostream>`, `<vector>`, etc.)
  3. Third-party headers
  4. Engine headers

### Comments

- Use `//` for single-line comments
- Use `/** */` for documentation comments
- Document public APIs
- Explain complex algorithms or non-obvious code

## C# Coding Standards

### Code Style

- **Standard**: C# latest (currently targeting .NET 6.0)
- **Indentation**: 4 spaces
- **Line Length**: Prefer lines under 120 characters

### Naming Conventions

- **Classes**: PascalCase (`Vector3`, `GameObject`, `MonoBehaviour`)
- **Public Properties**: PascalCase (`magnitude`, `normalized`)
- **Public Methods**: PascalCase (`GetComponent`, `SetActive`)
- **Private Fields**: camelCase (`_position`, `_rotation`) or camelCase without prefix
- **Parameters**: camelCase (`gameObject`, `component`)
- **Namespaces**: PascalCase (`Engine`, `Engine.Math`)

### Unity Compatibility

- **Match Unity API exactly** where possible
- **Use Unity naming conventions** (e.g., `Vector3` not `Vector3D`)
- **Follow Unity patterns** (e.g., `MonoBehaviour`, `Component`, `GameObject`)

### Example

```csharp
namespace Engine
{
    /// <summary>
    /// Representation of 3D vectors and points.
    /// Unity-compatible API.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    public struct Vector3
    {
        public float x;
        public float y;
        public float z;
        
        public Vector3(float x, float y, float z)
        {
            this.x = x;
            this.y = y;
            this.z = z;
        }
        
        public float magnitude => (float)Math.Sqrt(x * x + y * y + z * z);
        
        public Vector3 normalized
        {
            get
            {
                float mag = magnitude;
                if (mag > 1e-5f)
                {
                    return this / mag;
                }
                return zero;
            }
        }
    }
}
```

### XML Documentation

- Use XML documentation comments (`///`) for public APIs
- Include `<summary>` tags
- Document parameters with `<param>`
- Document return values with `<returns>`

## Architecture Guidelines

### Layer Dependencies

Follow the dependency rules defined in `docs/architecture.md`:

- **Application Layer (C#)** → **Core Layer (C++)** only
- **Core Layer** → **Systems Layer** / **Platform Layer**
- **Systems Layer** → **Render Layer** / **Platform Layer**
- **No circular dependencies**

### Module Organization

- Keep modules independent
- Use interfaces for cross-module communication
- Follow Unity's module organization patterns for C# code

## Testing Standards

### C++ Tests

- Use Google Test framework
- Place tests in `Tests/Core/ModuleName/`
- Test file naming: `ClassNameTest.cpp`
- Use descriptive test names: `TEST(ClassNameTest, MethodName_ShouldDoSomething)`

### C# Tests

- Use xUnit framework
- Place tests in `Scripts/Engine.Tests/ModuleName/`
- Test file naming: `ClassNameTests.cs`
- Use `[Fact]` for tests, `[Theory]` for parameterized tests

## CMake Standards

- Use modern CMake (3.15+)
- Use `target_*` commands instead of global commands
- Set `CMAKE_CXX_STANDARD` explicitly
- Use `option()` for build configuration

## Git Commit Messages

- Use clear, descriptive messages
- Start with a verb in imperative mood
- Reference issues when applicable
- Example: "Add Vector3d magnitude calculation"

## Code Review Checklist

- [ ] Code follows style guidelines
- [ ] Tests are included and passing
- [ ] Documentation is updated
- [ ] No circular dependencies introduced
- [ ] Unity API compatibility maintained (for C# code)
- [ ] Architecture guidelines followed

## Tools

### Formatting

- **C++**: Use `.clang-format` (when available)
- **C#**: Use Visual Studio or Rider default formatting
- **EditorConfig**: Follow `.editorconfig` settings

### Linting

- Enable compiler warnings
- Fix warnings before submitting PRs
- Use static analysis tools when available

## References

- [Unity C# Coding Conventions](https://docs.unity3d.com/Manual/CodingConventions.html)
- [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) (reference only, project may differ)
- [Microsoft C# Coding Conventions](https://docs.microsoft.com/en-us/dotnet/csharp/programming-guide/inside-a-program/coding-conventions)
