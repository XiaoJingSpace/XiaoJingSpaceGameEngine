# Physics System Library

file(GLOB_RECURSE PHYSICS_SOURCES
    "*.cpp"
    "*.h"
)

# Create Physics library
add_library(EnginePhysics STATIC ${PHYSICS_SOURCES})

# Include directories
target_include_directories(EnginePhysics PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/Engine/Core
)

# Link Bullet Physics libraries
if(BULLET_LIBRARIES)
    target_link_libraries(EnginePhysics PUBLIC
        ${BULLET_LIBRARIES}
    )
    
    target_include_directories(EnginePhysics PUBLIC
        ${BULLET_INCLUDE_DIRS}
    )
    
    # Define preprocessor macro for Bullet Physics availability
    target_compile_definitions(EnginePhysics PUBLIC
        BULLET_PHYSICS_AVAILABLE
    )
    
    message(STATUS "Physics system linked with Bullet Physics")
else()
    message(WARNING "Bullet Physics not available - Physics system will not compile")
    target_compile_definitions(EnginePhysics PUBLIC
        BULLET_PHYSICS_AVAILABLE=0
    )
endif()

# Link Core library
target_link_libraries(EnginePhysics PUBLIC
    EngineCore
)

# Compiler options
target_compile_options(EnginePhysics PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX->
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

# Export target
set(ENGINE_PHYSICS_TARGET EnginePhysics PARENT_SCOPE)
