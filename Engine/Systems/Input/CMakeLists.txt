cmake_minimum_required(VERSION 3.15)

# Input module
add_library(EngineInput STATIC
    Input.cpp
    InputManager.cpp
    InputBindings.cpp
    Gamepad.cpp
    InputMapping.cpp
)

target_include_directories(EngineInput PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core
    ${CMAKE_CURRENT_SOURCE_DIR}/../../UI
)

target_link_libraries(EngineInput PRIVATE
    EngineCore
)

# C++17 required
target_compile_features(EngineInput PUBLIC cxx_std_17)
