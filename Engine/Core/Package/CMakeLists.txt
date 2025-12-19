# Package System
file(GLOB PACKAGE_SOURCES
    "*.cpp"
    "*.h"
)

add_library(EnginePackage STATIC ${PACKAGE_SOURCES})

target_include_directories(EnginePackage PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_link_libraries(EnginePackage PUBLIC
    EngineCore
)

target_compile_options(EnginePackage PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX->
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)
