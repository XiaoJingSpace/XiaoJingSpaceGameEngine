# Tests CMake Configuration

cmake_minimum_required(VERSION 3.15)

# Enable testing
enable_testing()

# Google Test integration using FetchContent
include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/Engine
    ${CMAKE_SOURCE_DIR}/Engine/Core
    ${CMAKE_SOURCE_DIR}/Engine/Platform
)

# Core tests
add_subdirectory(Core)
