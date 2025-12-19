# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Test framework integration with Google Test
- C# test project with xUnit
- GitHub Actions CI/CD workflows
- Documentation: CONTRIBUTING.md, CHANGELOG.md, CODING_STANDARDS.md
- CMake build options: BUILD_TESTS, BUILD_EXAMPLES, BUILD_EDITOR
- Example project: Examples/BasicScene

### Changed
- Updated CMakeLists.txt to support optional test building

## [0.1.0] - Initial Release

### Added
- Core engine architecture with C++ backend and C# scripting layer
- Unity-compatible API for game developers
- ECS system for entity management
- Double precision math library
- Physics system integration with Bullet Physics
- Rendering abstraction layer (OpenGL/Vulkan/DirectX support)
- Platform abstraction layer (Windows/Linux/macOS)
- Scripting system with MonoBehaviour lifecycle
- Input system
- Audio system
- UI system with ImGui integration

### Documentation
- Architecture documentation
- Scripting integration guide
- Unity compatibility guide
