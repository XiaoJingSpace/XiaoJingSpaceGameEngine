cmake_minimum_required(VERSION 3.15)

# Animation module
add_library(EngineAnimation STATIC
    Animator.cpp
    PlayableDirector.cpp
)

target_include_directories(EngineAnimation PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Asset
)

target_link_libraries(EngineAnimation PRIVATE
    EngineCore
    EngineAsset
)

# C++17 required
target_compile_features(EngineAnimation PUBLIC cxx_std_17)
