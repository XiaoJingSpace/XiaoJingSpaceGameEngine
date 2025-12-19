# Platform Library
# Provides platform abstraction layer

file(GLOB_RECURSE PLATFORM_SOURCES
    "*.cpp"
    "*.h"
)

list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*pch.*")

# Exclude platform-specific files based on target platform
if(WIN32)
    list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*Linux.*")
    list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*macOS.*")
elseif(UNIX AND NOT APPLE)
    list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*Windows.*")
    list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*macOS.*")
elseif(APPLE)
    list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*Windows.*")
    list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*Linux.*")
endif()

add_library(EnginePlatform STATIC
    pch.h
    ${PLATFORM_SOURCES})

# Enable precompiled headers for MSVC
target_precompile_headers(EnginePlatform PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:pch.h>
)

target_include_directories(EnginePlatform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Platform-specific libraries
if(WIN32)
    # Windows-specific libraries
    # Note: Platform implementation uses Win32 API directly
elseif(UNIX AND NOT APPLE)
    # Linux-specific libraries (X11, etc.)
    find_package(X11 REQUIRED)
    target_link_libraries(EnginePlatform PUBLIC
        ${X11_LIBRARIES}
    )
    target_include_directories(EnginePlatform PUBLIC
        ${X11_INCLUDE_DIR}
    )
elseif(APPLE)
    # macOS-specific libraries (Cocoa, etc.)
    # Note: Platform implementation uses Cocoa API directly
endif()

# C++17 required
target_compile_features(EnginePlatform PUBLIC cxx_std_17)

# Compiler options
target_compile_options(EnginePlatform PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX- /Zc:__cplusplus>
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

# Add preprocessor definitions to help with namespace resolution
target_compile_definitions(EnginePlatform PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:_SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING>
)
