# Scripting Module
# Provides C# scripting bridge and lifecycle management

# Source files
set(SCRIPTING_SOURCES
    ScriptingBridge.cpp
    ScriptingBridge.h
    MonoRuntime.cpp
    MonoRuntime.h
    DotNetRuntime.cpp
    DotNetRuntime.h
    DotNetHosting.cpp
    DotNetHosting.h
    TimeManager.cpp
    TimeManager.h
    FixedUpdateManager.cpp
    FixedUpdateManager.h
)

# Create static library
add_library(EngineScripting STATIC ${SCRIPTING_SOURCES})

# Include directories
target_include_directories(EngineScripting PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core
)

# Link dependencies
target_link_libraries(EngineScripting PUBLIC
    EngineCore
)

# Compiler options
target_compile_options(EngineScripting PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX->
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

# C# Build Integration
# Build C# project before building C++ engine
if(WIN32)
    # Windows: Check common .NET installation paths
    if(DEFINED ENV{ProgramFiles})
        list(APPEND DOTNET_SEARCH_PATHS "$ENV{ProgramFiles}/dotnet")
    endif()
    if(DEFINED ENV{ProgramFiles\(x86\)})
        list(APPEND DOTNET_SEARCH_PATHS "$ENV{ProgramFiles\(x86\)}/dotnet")
    endif()
    if(DEFINED ENV{LOCALAPPDATA})
        list(APPEND DOTNET_SEARCH_PATHS "$ENV{LOCALAPPDATA}/Microsoft/dotnet")
    endif()
    if(DEFINED ENV{USERPROFILE})
        list(APPEND DOTNET_SEARCH_PATHS "$ENV{USERPROFILE}/.dotnet")
    endif()
else()
    # Unix-like systems
    list(APPEND DOTNET_SEARCH_PATHS /usr/local/bin /usr/bin /opt/dotnet)
endif()

find_program(DOTNET_EXE "dotnet" PATHS ${DOTNET_SEARCH_PATHS})

if(DOTNET_EXE)
    message(STATUS "Found .NET SDK: ${DOTNET_EXE}")
    
    # C# project path
    set(CS_PROJECT_PATH "${CMAKE_SOURCE_DIR}/Scripts/Engine/Engine.csproj")
    set(CS_OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin/Engine")
    
    # Build C# project
    add_custom_command(
        OUTPUT "${CS_OUTPUT_DIR}/Engine.dll"
        COMMAND ${DOTNET_EXE} build "${CS_PROJECT_PATH}" 
            --configuration $<IF:$<CONFIG:Debug>,Debug,Release>
            --output "${CS_OUTPUT_DIR}"
            --verbosity minimal
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/Scripts"
        COMMENT "Building C# Engine assembly..."
        DEPENDS "${CS_PROJECT_PATH}"
    )
    
    # Custom target for C# build
    add_custom_target(EngineCS
        DEPENDS "${CS_OUTPUT_DIR}/Engine.dll"
        COMMENT "C# Engine assembly"
    )
    
    # Make EngineScripting depend on C# build
    add_dependencies(EngineScripting EngineCS)
    
    # Copy C# DLL to output directory
    add_custom_command(TARGET EngineScripting POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CS_OUTPUT_DIR}/Engine.dll"
            "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Engine.dll"
        COMMENT "Copying C# Engine.dll to output directory"
    )
    
    message(STATUS "C# build integration configured")
else()
    message(WARNING ".NET SDK not found - C# scripts will not be built")
    message(WARNING "Please install .NET SDK from https://dotnet.microsoft.com/download")
endif()

# Export for use by other modules
set(ENGINE_SCRIPTING_LIBRARIES EngineScripting PARENT_SCOPE)
