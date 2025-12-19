cmake_minimum_required(VERSION 3.15)

# Rendering Systems module
add_library(EngineRenderingSystems STATIC
    Camera.h
    Camera.cpp
    Light.h
    Light.cpp
    MeshRenderer.h
    MeshRenderer.cpp
    LightingSystem.h
    LightingSystem.cpp
    RenderSystem.h
    RenderSystem.cpp
    ShadowSystem.h
    ShadowSystem.cpp
    PostProcessing/PostProcessingStack.h
    PostProcessing/PostProcessingStack.cpp
    PostProcessing/PostProcessEffect.h
    PostProcessing/PostProcessEffect.cpp
)

target_include_directories(EngineRenderingSystems PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Renderer
)

target_link_libraries(EngineRenderingSystems PRIVATE
    EngineCore
    EngineRenderer
    EngineAsset
)

# C++17 required
target_compile_features(EngineRenderingSystems PUBLIC cxx_std_17)
