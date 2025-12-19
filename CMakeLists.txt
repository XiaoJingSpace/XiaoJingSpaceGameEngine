cmake_minimum_required(VERSION 3.15)
project(XiaoJingSpaceGameEngine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(BUILD_TESTS "Build test suite" ON)
option(BUILD_EXAMPLES "Build example projects" OFF)
option(BUILD_EDITOR "Build editor tools" OFF)

# Enable testing if BUILD_TESTS is ON
if(BUILD_TESTS)
    enable_testing()
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Third-party dependencies (must be before Engine modules)
add_subdirectory(ThirdParty)

# Engine Platform Layer (must be first, other modules depend on it)
add_subdirectory(Engine/Platform)

# Engine Core Library
add_subdirectory(Engine/Core)

# Engine Asset System
add_subdirectory(Engine/Asset)

# Engine Renderer Layer
add_subdirectory(Engine/Renderer)

# Engine Scripting Module (C# bridge and lifecycle management)
add_subdirectory(Engine/Scripting)

# Engine Systems
add_subdirectory(Engine/Systems/Physics)
add_subdirectory(Engine/Systems/Animation)
add_subdirectory(Engine/Systems/Input)
add_subdirectory(Engine/Systems/Audio)
add_subdirectory(Engine/Systems/Rendering)

# Engine UI Layer
add_subdirectory(Engine/UI)

# Engine Application Framework
add_subdirectory(Engine/Application)

# Main Application Executable
add_executable(XiaoJingSpaceGameEngine
    Application/main.cpp
)

target_link_libraries(XiaoJingSpaceGameEngine PRIVATE
    EngineApplication
    EngineUI
    EngineRenderer
    EngineScripting
    EnginePhysics
    EngineAnimation
    EngineInput
    EngineAudio
    EngineAsset
    EngineCore
    EnginePlugin
    EnginePackage
    EnginePlatform
)

# C++17 required
target_compile_features(XiaoJingSpaceGameEngine PUBLIC cxx_std_17)

# Tests (optional)
if(BUILD_TESTS)
    add_subdirectory(Tests)
endif()

# Examples (optional)
if(BUILD_EXAMPLES)
    add_subdirectory(Examples)
endif()
