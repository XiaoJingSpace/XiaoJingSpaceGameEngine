# Renderer Library
# Provides rendering API abstraction and implementations

file(GLOB_RECURSE RENDERER_SOURCES
    "*.cpp"
    "*.h"
)

# Exclude Vulkan sources if Vulkan is not available
find_package(Vulkan QUIET)
if(NOT Vulkan_FOUND)
    # Remove Vulkan sources from the list
    list(FILTER RENDERER_SOURCES EXCLUDE REGEX ".*Vulkan.*")
    message(STATUS "EngineRenderer: Excluding Vulkan sources (Vulkan SDK not found)")
endif()

add_library(EngineRenderer STATIC ${RENDERER_SOURCES})

target_include_directories(EngineRenderer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Link OpenGL loader (GLAD or GLEW) and OpenGL (required for OpenGL backend)
if(TARGET opengl_loader)
    target_link_libraries(EngineRenderer PUBLIC opengl_loader)
    target_include_directories(EngineRenderer PUBLIC ${OPENGL_LOADER_INCLUDE_DIRS})
    if(OPENGL_LOADER_TYPE STREQUAL "GLAD")
        target_compile_definitions(EngineRenderer PUBLIC GLAD_AVAILABLE)
        message(STATUS "EngineRenderer: GLAD linked")
    elseif(OPENGL_LOADER_TYPE STREQUAL "GLEW")
        target_compile_definitions(EngineRenderer PUBLIC GLEW_AVAILABLE)
        message(STATUS "EngineRenderer: GLEW linked")
    endif()
endif()

find_package(OpenGL QUIET)
if(OpenGL_FOUND)
    target_link_libraries(EngineRenderer PUBLIC OpenGL::GL)
    target_compile_definitions(EngineRenderer PUBLIC OPENGL_AVAILABLE)
    message(STATUS "EngineRenderer: OpenGL backend enabled")
else()
    message(WARNING "EngineRenderer: OpenGL not found - OpenGL backend disabled")
    message(WARNING "  Install OpenGL development libraries:")
    message(WARNING "    Linux: sudo apt-get install libgl1-mesa-dev")
    message(WARNING "    macOS: OpenGL should be available by default")
    message(WARNING "    Windows: OpenGL provided by Windows SDK")
endif()

# Platform-specific libraries
if(WIN32)
    # Windows-specific libraries for DirectX
    # D3DCompiler is part of Windows SDK (included with Visual Studio)
    # DirectX headers and libraries should be available via Windows SDK
    
    # Try to find Windows SDK
    get_filename_component(WINDOWS_SDK_DIR "[HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows Kits\\Installed Roots;KitsRoot10]" ABSOLUTE)
    
    if(WINDOWS_SDK_DIR AND EXISTS "${WINDOWS_SDK_DIR}")
        # Find latest SDK version
        file(GLOB SDK_VERSIONS "${WINDOWS_SDK_DIR}/Include/*")
        list(SORT SDK_VERSIONS)
        list(REVERSE SDK_VERSIONS)
        
        if(SDK_VERSIONS)
            list(GET SDK_VERSIONS 0 FIRST_SDK_PATH)
            get_filename_component(LATEST_SDK_VERSION "${FIRST_SDK_PATH}" NAME)
            
            # Check for DirectX headers
            set(D3D11_HEADER "${WINDOWS_SDK_DIR}/Include/${LATEST_SDK_VERSION}/um/d3d11.h")
            set(D3D12_HEADER "${WINDOWS_SDK_DIR}/Include/${LATEST_SDK_VERSION}/um/d3d12.h")
            
            if(EXISTS ${D3D11_HEADER} AND EXISTS ${D3D12_HEADER})
                # Link DirectX libraries
                target_link_libraries(EngineRenderer PRIVATE
                    d3dcompiler
                    dxgi
                    d3d11
                    d3d12
                )
                target_compile_definitions(EngineRenderer PUBLIC DIRECTX_AVAILABLE)
                message(STATUS "EngineRenderer: DirectX backend enabled (SDK ${LATEST_SDK_VERSION})")
                message(STATUS "EngineRenderer: Linked with DirectX libraries (d3dcompiler, dxgi, d3d11, d3d12)")
            else()
                message(WARNING "EngineRenderer: DirectX headers not found - DirectX backend disabled")
                message(WARNING "  Please install Windows SDK with DirectX support via Visual Studio Installer")
            endif()
        else()
            message(WARNING "EngineRenderer: No Windows SDK versions found - DirectX backend disabled")
        endif()
    else()
        message(WARNING "EngineRenderer: Windows SDK not found - DirectX backend disabled")
        message(WARNING "  Please install Windows SDK via Visual Studio Installer")
    endif()
endif()

# Vulkan support (optional)
# Note: Vulkan package was already found above, but we check again for clarity
if(Vulkan_FOUND)
    target_link_libraries(EngineRenderer PUBLIC Vulkan::Vulkan)
    target_include_directories(EngineRenderer PUBLIC ${Vulkan_INCLUDE_DIRS})
    target_compile_definitions(EngineRenderer PUBLIC VULKAN_AVAILABLE)
    message(STATUS "EngineRenderer: Vulkan backend enabled")
    message(STATUS "EngineRenderer: Vulkan SDK version: ${Vulkan_VERSION}")
else()
    message(STATUS "EngineRenderer: Vulkan not found - Vulkan backend will not be available")
    message(STATUS "  Download Vulkan SDK from: https://vulkan.lunarg.com/sdk/home")
    message(STATUS "  Set VULKAN_SDK environment variable after installation")
endif()

# C++17 required
target_compile_features(EngineRenderer PUBLIC cxx_std_17)

# Compiler options
target_compile_options(EngineRenderer PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX->
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)
