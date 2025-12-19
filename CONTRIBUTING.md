# Contributing to XiaoJingSpaceGameEngine

Thank you for your interest in contributing to XiaoJingSpaceGameEngine! This document provides guidelines and instructions for contributing to the project.

## Code of Conduct

- Be respectful and considerate of others
- Welcome newcomers and help them learn
- Focus on constructive feedback
- Respect different viewpoints and experiences

## Getting Started

### Development Environment Setup

1. **Clone the repository**
   ```bash
   git clone https://github.com/yourusername/XiaoJingSpaceGameEngine.git
   cd XiaoJingSpaceGameEngine
   ```

2. **Set up dependencies**
   - Follow instructions in `ThirdParty/README.md` to set up Bullet Physics
   - Ensure CMake 3.15+ is installed
   - Install .NET 6.0 SDK for C# development

3. **Build the project**
   ```bash
   mkdir build
   cd build
   cmake ..
   cmake --build .
   ```

### Development Workflow

1. **Create a branch**
   ```bash
   git checkout -b feature/your-feature-name
   ```

2. **Make your changes**
   - Follow the coding standards (see `docs/CODING_STANDARDS.md`)
   - Write tests for new features
   - Update documentation as needed

3. **Test your changes**
   ```bash
   # Run C++ tests
   cd build
   ctest --output-on-failure
   
   # Run C# tests
   dotnet test Scripts/Engine.Tests/Engine.Tests.csproj
   ```

4. **Commit your changes**
   - Write clear, descriptive commit messages
   - Follow conventional commit format when possible

5. **Push and create a Pull Request**
   - Push your branch to GitHub
   - Create a PR with a clear description of changes
   - Reference any related issues

## Code Standards

### C++ Code Style

- Use C++17 standard
- Follow the existing code style in the project
- Use `#pragma once` for header guards
- Use double precision (`double`) for math operations
- Namespace: `Engine::ModuleName`
- Naming: PascalCase for classes, camelCase for functions/variables

### C# Code Style

- Follow Unity naming conventions
- PascalCase for classes and public members
- camelCase for private fields
- Namespace: `Engine` or `Engine.ModuleName`
- Match Unity API exactly where possible

### Architecture Guidelines

- **Respect layer boundaries**: See `docs/architecture.md` for dependency rules
- **Unity compatibility**: C# API should match Unity's API
- **Double precision**: Use `double` for math operations (C++ side)
- **No circular dependencies**: Modules should not depend on each other circularly

## Testing Requirements

- **C++ tests**: Add tests in `Tests/Core/` for new C++ features
- **C# tests**: Add tests in `Scripts/Engine.Tests/` for new C# features
- **Coverage**: Aim for reasonable test coverage, especially for core functionality

## Pull Request Process

1. **Before submitting**
   - Ensure all tests pass
   - Update documentation if needed
   - Check that code follows style guidelines

2. **PR Description**
   - Describe what changes were made
   - Explain why the changes were needed
   - Reference related issues
   - Include screenshots for UI changes

3. **Review process**
   - Address review comments promptly
   - Make requested changes in new commits
   - Keep PRs focused on a single feature/fix

## Reporting Issues

When reporting bugs or requesting features:

- Use the issue templates
- Provide clear descriptions
- Include reproduction steps for bugs
- Specify platform and version information

## Questions?

- Check existing documentation in `docs/`
- Review `docs/architecture.md` for architecture questions
- Open a discussion for general questions

Thank you for contributing!
