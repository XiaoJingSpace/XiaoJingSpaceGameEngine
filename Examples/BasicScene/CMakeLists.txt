# Basic Scene Example

cmake_minimum_required(VERSION 3.15)

# Example executable
add_executable(BasicSceneExample
    main.cpp
    BasicScene.cpp
    BasicScene.h
)

target_link_libraries(BasicSceneExample PRIVATE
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

target_include_directories(BasicSceneExample PRIVATE
    ${CMAKE_SOURCE_DIR}/Engine
)

# C++17 required
target_compile_features(BasicSceneExample PUBLIC cxx_std_17)
