cmake_minimum_required(VERSION 3.15)

# Build module
add_library(EngineBuild STATIC
    BuildPipeline.cpp
    BuildOptions.cpp
    AssetBundler.cpp
    ScriptCompiler.cpp
)

target_include_directories(EngineBuild PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core
    ${CMAKE_CURRENT_SOURCE_DIR}/../Asset
)

target_link_libraries(EngineBuild PRIVATE
    EngineCore
    EngineAsset
)

# Platform-specific builders
if(WIN32)
    add_subdirectory(Windows)
elseif(UNIX AND NOT APPLE)
    add_subdirectory(Linux)
elseif(APPLE)
    add_subdirectory(macOS)
endif()

# C++17 required
target_compile_features(EngineBuild PUBLIC cxx_std_17)
