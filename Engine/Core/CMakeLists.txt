# Core Engine Library
file(GLOB_RECURSE CORE_SOURCES
    "*.cpp"
    "*.h"
    "*.hpp"
)

# Exclude Plugin and Package directories from glob (they have their own sources)
list(FILTER CORE_SOURCES EXCLUDE REGEX ".*Plugin.*")
list(FILTER CORE_SOURCES EXCLUDE REGEX ".*Package.*")
list(FILTER CORE_SOURCES EXCLUDE REGEX ".*pch.*")

add_library(EngineCore STATIC
    pch.h
    Log.cpp ${CORE_SOURCES})

# Enable precompiled headers for MSVC
target_precompile_headers(EngineCore PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:pch.h>
)

# Plugin module
add_subdirectory(Plugin)

# Package module
add_subdirectory(Package)

target_include_directories(EngineCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../UI
)

# Add ImGui include directories if available (needed for ImGuiRenderer.h)
if(TARGET imgui AND IMGUI_INCLUDE_DIRS)
    target_include_directories(EngineCore PUBLIC
        ${IMGUI_INCLUDE_DIRS}
    )
endif()

target_compile_options(EngineCore PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX- /Zc:__cplusplus>
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

# Add preprocessor definitions to help with namespace resolution
target_compile_definitions(EngineCore PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:_SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING>
)
