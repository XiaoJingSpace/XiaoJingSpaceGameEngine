# Application Library
# Provides application framework and main loop

set(APPLICATION_SOURCES
    Application.h
    Application.cpp
    Window.h
    Window.cpp
)

add_library(EngineApplication STATIC ${APPLICATION_SOURCES})

target_include_directories(EngineApplication PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(EngineApplication PUBLIC
    EngineCore
    EngineScripting
    EnginePhysics
    EngineUI
)

# Compiler options
target_compile_options(EngineApplication PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX->
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

# C++17 required
target_compile_features(EngineApplication PUBLIC cxx_std_17)
