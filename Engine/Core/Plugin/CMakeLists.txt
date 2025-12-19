# Plugin System
file(GLOB PLUGIN_SOURCES
    "*.cpp"
    "*.h"
)

add_library(EnginePlugin STATIC ${PLUGIN_SOURCES})

target_include_directories(EnginePlugin PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_link_libraries(EnginePlugin PUBLIC
    EngineCore
)

target_compile_options(EnginePlugin PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX->
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)
