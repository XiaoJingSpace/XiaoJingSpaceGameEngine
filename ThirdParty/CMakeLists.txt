# Third-Party Dependencies CMake Configuration

cmake_minimum_required(VERSION 3.15)

# ============================================================================
# Bullet Physics 3 Integration
# ============================================================================

set(BULLET_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/bullet3)

# Check if Bullet Physics exists
if(EXISTS ${BULLET_ROOT}/CMakeLists.txt)
    message(STATUS "Found Bullet Physics at: ${BULLET_ROOT}")
    
    # Bullet Physics configuration
    option(BUILD_BULLET2_DEMOS "Build Bullet demos" OFF)
    option(BUILD_BULLET3 "Build Bullet3" ON)
    option(BUILD_EXTRAS "Build Bullet extras" OFF)
    option(BUILD_UNIT_TESTS "Build Bullet unit tests" OFF)
    option(USE_DOUBLE_PRECISION "Use double precision" ON)
    option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
    
    # Disable Bullet's own examples and demos
    set(BUILD_BULLET2_DEMOS OFF CACHE BOOL "Build Bullet demos" FORCE)
    set(BUILD_EXTRAS OFF CACHE BOOL "Build Bullet extras" FORCE)
    set(BUILD_UNIT_TESTS OFF CACHE BOOL "Build Bullet unit tests" FORCE)
    
    # Force double precision mode
    set(USE_DOUBLE_PRECISION ON CACHE BOOL "Use double precision" FORCE)
    
    # Build as static libraries
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)
    
    # Add Bullet Physics subdirectory
    add_subdirectory(${BULLET_ROOT} bullet3_build EXCLUDE_FROM_ALL)
    
    # Create imported targets alias for easier use
    if(TARGET Bullet3Common)
        add_library(BulletPhysics::Common ALIAS Bullet3Common)
    endif()
    
    if(TARGET BulletCollision)
        add_library(BulletPhysics::Collision ALIAS BulletCollision)
    endif()
    
    if(TARGET BulletDynamics)
        add_library(BulletPhysics::Dynamics ALIAS BulletDynamics)
    endif()
    
    if(TARGET LinearMath)
        add_library(BulletPhysics::LinearMath ALIAS LinearMath)
    endif()
    
    # Set Bullet Physics include directories
    set(BULLET_INCLUDE_DIRS
        ${BULLET_ROOT}/src
        ${CMAKE_BINARY_DIR}/bullet3_build/src
    )
    
    # Set Bullet Physics libraries
    set(BULLET_LIBRARIES
        BulletPhysics::Dynamics
        BulletPhysics::Collision
        BulletPhysics::Common
        BulletPhysics::LinearMath
    )
    
    message(STATUS "Bullet Physics configured with double precision mode")
    message(STATUS "Bullet include dirs: ${BULLET_INCLUDE_DIRS}")
    
else()
    message(WARNING "Bullet Physics not found at ${BULLET_ROOT}")
    message(WARNING "Please follow instructions in ThirdParty/README.md to set up Bullet Physics")
    message(WARNING "The physics system will not be available")
    
    # Create dummy targets to prevent build errors
    add_library(BulletPhysics::Common INTERFACE)
    add_library(BulletPhysics::Collision INTERFACE)
    add_library(BulletPhysics::Dynamics INTERFACE)
    add_library(BulletPhysics::LinearMath INTERFACE)
    
    set(BULLET_INCLUDE_DIRS "")
    set(BULLET_LIBRARIES "")
endif()

# Export variables for use in parent CMakeLists.txt
set(BULLET_INCLUDE_DIRS ${BULLET_INCLUDE_DIRS} PARENT_SCOPE)
set(BULLET_LIBRARIES ${BULLET_LIBRARIES} PARENT_SCOPE)

# ============================================================================
# Renderer Dependencies Detection and Configuration
# ============================================================================

# OpenGL - Required for OpenGL backend
find_package(OpenGL QUIET)
if(OpenGL_FOUND)
    message(STATUS "OpenGL found: ${OPENGL_LIBRARIES}")
    set(OPENGL_AVAILABLE TRUE PARENT_SCOPE)
else()
    message(WARNING "OpenGL not found - OpenGL backend will not be available")
    message(WARNING "  Linux: sudo apt-get install libgl1-mesa-dev")
    message(WARNING "  macOS: OpenGL should be available by default")
    message(WARNING "  Windows: OpenGL provided by Windows SDK")
    set(OPENGL_AVAILABLE FALSE PARENT_SCOPE)
endif()

# DirectX - Windows only
if(WIN32)
    # Check for Windows SDK
    get_filename_component(WINDOWS_SDK_DIR "[HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows Kits\\Installed Roots;KitsRoot10]" ABSOLUTE)
    
    if(WINDOWS_SDK_DIR AND EXISTS "${WINDOWS_SDK_DIR}")
        # Find latest SDK version
        file(GLOB SDK_VERSIONS "${WINDOWS_SDK_DIR}/Include/*")
        list(SORT SDK_VERSIONS)
        list(REVERSE SDK_VERSIONS)
        
        if(SDK_VERSIONS)
            list(GET SDK_VERSIONS 0 FIRST_SDK_PATH)
            get_filename_component(LATEST_SDK_VERSION "${FIRST_SDK_PATH}" NAME)
            message(STATUS "Windows SDK found: ${LATEST_SDK_VERSION}")
            
            # Check for DirectX headers
            set(D3D11_HEADER "${WINDOWS_SDK_DIR}/Include/${LATEST_SDK_VERSION}/um/d3d11.h")
            set(D3D12_HEADER "${WINDOWS_SDK_DIR}/Include/${LATEST_SDK_VERSION}/um/d3d12.h")
            set(D3DCOMPILER_HEADER "${WINDOWS_SDK_DIR}/Include/${LATEST_SDK_VERSION}/um/d3dcompiler.h")
            
            if(EXISTS ${D3D11_HEADER} AND EXISTS ${D3D12_HEADER} AND EXISTS ${D3DCOMPILER_HEADER})
                message(STATUS "DirectX headers found: D3D11, D3D12, D3DCompiler")
                set(DIRECTX_AVAILABLE TRUE PARENT_SCOPE)
                set(DIRECTX_SDK_VERSION ${LATEST_SDK_VERSION} PARENT_SCOPE)
            else()
                message(WARNING "DirectX headers not found - DirectX backend will not be available")
                set(DIRECTX_AVAILABLE FALSE PARENT_SCOPE)
            endif()
        else()
            message(WARNING "No Windows SDK versions found")
            set(DIRECTX_AVAILABLE FALSE PARENT_SCOPE)
        endif()
    else()
        message(WARNING "Windows SDK not found - DirectX backend will not be available")
        message(WARNING "  Please install Windows SDK via Visual Studio Installer")
        set(DIRECTX_AVAILABLE FALSE PARENT_SCOPE)
    endif()
else()
    set(DIRECTX_AVAILABLE FALSE PARENT_SCOPE)
endif()

# Vulkan - Optional
find_package(Vulkan QUIET)
if(Vulkan_FOUND)
    message(STATUS "Vulkan SDK found: ${Vulkan_INCLUDE_DIRS}")
    message(STATUS "  Version: ${Vulkan_VERSION}")
    set(VULKAN_AVAILABLE TRUE PARENT_SCOPE)
else()
    message(STATUS "Vulkan SDK not found - Vulkan backend will not be available")
    message(STATUS "  Download from: https://vulkan.lunarg.com/sdk/home")
    message(STATUS "  Set VULKAN_SDK environment variable after installation")
    set(VULKAN_AVAILABLE FALSE PARENT_SCOPE)
endif()

# Shaderc - Optional (for SPIR-V compilation)
find_package(shaderc QUIET)
if(shaderc_FOUND)
    message(STATUS "Shaderc found: ${shaderc_VERSION}")
    set(SHADERC_AVAILABLE TRUE PARENT_SCOPE)
else()
    message(STATUS "Shaderc not found - SPIR-V compilation will use fallback")
    message(STATUS "  Install via: vcpkg install shaderc (Windows)")
    message(STATUS "  or: sudo apt-get install libshaderc-dev (Linux)")
    message(STATUS "  or: brew install shaderc (macOS)")
    set(SHADERC_AVAILABLE FALSE PARENT_SCOPE)
endif()

# Export availability flags
set(OPENGL_AVAILABLE ${OPENGL_AVAILABLE} PARENT_SCOPE)
set(DIRECTX_AVAILABLE ${DIRECTX_AVAILABLE} PARENT_SCOPE)
set(VULKAN_AVAILABLE ${VULKAN_AVAILABLE} PARENT_SCOPE)
set(SHADERC_AVAILABLE ${SHADERC_AVAILABLE} PARENT_SCOPE)

# ============================================================================
# Dear ImGui Integration
# ============================================================================

set(IMGUI_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/imgui)

# Check if ImGui exists
if(EXISTS ${IMGUI_ROOT}/imgui.h)
    message(STATUS "Found ImGui at: ${IMGUI_ROOT}")
    
    # ImGui source files
    set(IMGUI_SOURCES
        ${IMGUI_ROOT}/imgui.cpp
        ${IMGUI_ROOT}/imgui_demo.cpp
        ${IMGUI_ROOT}/imgui_draw.cpp
        ${IMGUI_ROOT}/imgui_tables.cpp
        ${IMGUI_ROOT}/imgui_widgets.cpp
    )
    
    # Platform-specific implementations
    if(WIN32)
        list(APPEND IMGUI_SOURCES
            ${IMGUI_ROOT}/backends/imgui_impl_win32.cpp
        )
    elseif(APPLE)
        # macOS implementation (if using Cocoa)
        # list(APPEND IMGUI_SOURCES
        #     ${IMGUI_ROOT}/backends/imgui_impl_osx.mm
        # )
    elseif(UNIX)
        # Linux implementation (X11/Wayland)
        # list(APPEND IMGUI_SOURCES
        #     ${IMGUI_ROOT}/backends/imgui_impl_x11.cpp
        # )
    endif()
    
    # Renderer backend implementations
    list(APPEND IMGUI_SOURCES
        ${IMGUI_ROOT}/backends/imgui_impl_opengl3.cpp
    )
    
    # Create ImGui static library
    add_library(imgui STATIC ${IMGUI_SOURCES})
    
    # Include directories
    target_include_directories(imgui PUBLIC
        ${IMGUI_ROOT}
        ${IMGUI_ROOT}/backends
    )
    
    # Platform-specific includes and libraries
    if(WIN32)
        target_include_directories(imgui PUBLIC
            ${IMGUI_ROOT}/backends
        )
    endif()
    
    # Compiler options
    target_compile_definitions(imgui PRIVATE
        IMGUI_IMPL_OPENGL_LOADER_GLAD
    )
    
    # C++17 required
    target_compile_features(imgui PUBLIC cxx_std_17)
    
    # Export ImGui target
    set(IMGUI_TARGET imgui PARENT_SCOPE)
    set(IMGUI_INCLUDE_DIRS 
        ${IMGUI_ROOT}
        ${IMGUI_ROOT}/backends
        PARENT_SCOPE
    )
    
    message(STATUS "ImGui configured successfully")
    message(STATUS "ImGui include dirs: ${IMGUI_INCLUDE_DIRS}")
    
else()
    message(WARNING "ImGui not found at ${IMGUI_ROOT}")
    message(WARNING "Please add ImGui as a git submodule:")
    message(WARNING "  git submodule add https://github.com/ocornut/imgui.git ThirdParty/imgui")
    message(WARNING "Or download manually from: https://github.com/ocornut/imgui")
    message(WARNING "The UI system will not compile without ImGui")
    
    # Create dummy target to prevent build errors
    add_library(imgui INTERFACE)
    set(IMGUI_TARGET imgui PARENT_SCOPE)
    set(IMGUI_INCLUDE_DIRS "" PARENT_SCOPE)
endif()

# ============================================================================
# ImGuizmo Integration
# ============================================================================

set(IMGUIZMO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/imguizmo)

# Check if ImGuizmo exists
if(EXISTS ${IMGUIZMO_ROOT}/ImGuizmo.h)
    message(STATUS "Found ImGuizmo at: ${IMGUIZMO_ROOT}")
    
    # ImGuizmo source files
    set(IMGUIZMO_SOURCES
        ${IMGUIZMO_ROOT}/ImGuizmo.cpp
        ${IMGUIZMO_ROOT}/ImGuizmo.h
    )
    
    # Create ImGuizmo static library
    add_library(imguizmo STATIC ${IMGUIZMO_SOURCES})
    
    # Include directories
    target_include_directories(imguizmo PUBLIC
        ${IMGUIZMO_ROOT}
    )
    
    # Link against ImGui
    if(TARGET imgui)
        target_link_libraries(imguizmo PUBLIC imgui)
    endif()
    
    # C++17 required
    target_compile_features(imguizmo PUBLIC cxx_std_17)
    
    # Export ImGuizmo target
    set(IMGUIZMO_TARGET imguizmo PARENT_SCOPE)
    set(IMGUIZMO_INCLUDE_DIRS ${IMGUIZMO_ROOT} PARENT_SCOPE)
    
    message(STATUS "ImGuizmo configured successfully")
    
else()
    message(WARNING "ImGuizmo not found at ${IMGUIZMO_ROOT}")
    message(WARNING "Please add ImGuizmo as a git submodule:")
    message(WARNING "  git submodule add https://github.com/CedricGuillemet/ImGuizmo.git ThirdParty/imguizmo")
    message(WARNING "Or download manually from: https://github.com/CedricGuillemet/ImGuizmo")
    message(WARNING "Gizmo operations will use fallback implementation")
    
    # Create dummy target to prevent build errors
    add_library(imguizmo INTERFACE)
    set(IMGUIZMO_TARGET imguizmo PARENT_SCOPE)
    set(IMGUIZMO_INCLUDE_DIRS "" PARENT_SCOPE)
endif()

# ============================================================================
# GLAD/GLEW Integration (OpenGL Extension Loading)
# ============================================================================

# Try GLAD first (preferred), then fallback to GLEW
set(GLAD_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/glad_generated)
set(GLEW_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/glew)

# Check for GLAD first (preferred)
set(GLAD_AVAILABLE FALSE)
if(EXISTS "${GLAD_ROOT}/include/glad/gl.h" AND EXISTS "${GLAD_ROOT}/src/glad.c")
    set(GLAD_AVAILABLE TRUE)
    set(GLAD_SOURCES "${GLAD_ROOT}/src/glad.c")
    set(GLAD_INCLUDE_DIR "${GLAD_ROOT}/include")
    message(STATUS "Found GLAD at: ${GLAD_ROOT}")
endif()

# Check if GLEW exists (fallback)
set(GLEW_AVAILABLE FALSE)
if(NOT GLAD_AVAILABLE AND EXISTS ${GLEW_ROOT})
    message(STATUS "Found GLEW at: ${GLEW_ROOT}")
    
    # Find GLEW source files (try common locations)
    set(GLEW_SOURCES "")
    if(EXISTS "${GLEW_ROOT}/src/glew.c")
        set(GLEW_SOURCES "${GLEW_ROOT}/src/glew.c")
    elseif(EXISTS "${GLEW_ROOT}/auto/src/glew.c")
        set(GLEW_SOURCES "${GLEW_ROOT}/auto/src/glew.c")
    else()
        file(GLOB_RECURSE GLEW_SOURCES "${GLEW_ROOT}/*/glew.c")
    endif()
    
    # Find GLEW header (try common locations)
    set(GLEW_INCLUDE_DIR "")
    if(EXISTS "${GLEW_ROOT}/include/GL/glew.h")
        set(GLEW_INCLUDE_DIR "${GLEW_ROOT}/include")
    elseif(EXISTS "${GLEW_ROOT}/auto/include/GL/glew.h")
        set(GLEW_INCLUDE_DIR "${GLEW_ROOT}/auto/include")
    else()
        file(GLOB_RECURSE GLEW_HEADER_FILES "${GLEW_ROOT}/*/glew.h")
        if(GLEW_HEADER_FILES)
            list(GET GLEW_HEADER_FILES 0 GLEW_HEADER_TEMP)
            get_filename_component(GLEW_INCLUDE_DIR "${GLEW_HEADER_TEMP}" DIRECTORY)
            get_filename_component(GLEW_INCLUDE_DIR "${GLEW_INCLUDE_DIR}" DIRECTORY)
        endif()
    endif()
    
    if(GLEW_SOURCES AND GLEW_INCLUDE_DIR)
        set(GLEW_AVAILABLE TRUE)
    endif()
endif()

# Create OpenGL loader library (GLAD or GLEW)
if(GLAD_AVAILABLE)
    # Use GLAD
    add_library(opengl_loader STATIC ${GLAD_SOURCES})
    target_include_directories(opengl_loader PUBLIC ${GLAD_INCLUDE_DIR})
    target_compile_definitions(opengl_loader PUBLIC GLAD_AVAILABLE)
    
    # Platform-specific settings
    if(WIN32)
        target_link_libraries(opengl_loader PUBLIC opengl32)
    else()
        find_package(OpenGL QUIET)
        if(OpenGL_FOUND)
            target_link_libraries(opengl_loader PUBLIC OpenGL::GL)
        endif()
    endif()
    
    target_compile_features(opengl_loader PUBLIC cxx_std_17)
    
    set(OPENGL_LOADER_TARGET opengl_loader PARENT_SCOPE)
    set(OPENGL_LOADER_INCLUDE_DIRS ${GLAD_INCLUDE_DIR} PARENT_SCOPE)
    set(OPENGL_LOADER_TYPE "GLAD" PARENT_SCOPE)
    
    message(STATUS "GLAD configured successfully")
    message(STATUS "GLAD sources: ${GLAD_SOURCES}")
    message(STATUS "GLAD include dir: ${GLAD_INCLUDE_DIRS}")
elseif(GLEW_AVAILABLE)
    # Use GLEW
    add_library(opengl_loader STATIC ${GLEW_SOURCES})
    target_include_directories(opengl_loader PUBLIC ${GLEW_INCLUDE_DIR})
    target_compile_definitions(opengl_loader PUBLIC GLEW_AVAILABLE GLEW_STATIC)
    
    # Platform-specific settings
    if(WIN32)
        target_link_libraries(opengl_loader PUBLIC opengl32)
    else()
        find_package(OpenGL QUIET)
        if(OpenGL_FOUND)
            target_link_libraries(opengl_loader PUBLIC OpenGL::GL)
        endif()
    endif()
    
    target_compile_features(opengl_loader PUBLIC cxx_std_17)
    
    set(OPENGL_LOADER_TARGET opengl_loader PARENT_SCOPE)
    set(OPENGL_LOADER_INCLUDE_DIRS ${GLEW_INCLUDE_DIR} PARENT_SCOPE)
    set(OPENGL_LOADER_TYPE "GLEW" PARENT_SCOPE)
    
    message(STATUS "GLEW configured successfully")
    message(STATUS "GLEW sources: ${GLEW_SOURCES}")
    message(STATUS "GLEW include dir: ${GLEW_INCLUDE_DIRS}")
else()
    # No OpenGL loader available
    message(WARNING "No OpenGL loader found (GLAD or GLEW)")
    message(WARNING "  GLAD: Download from https://glad.sh and extract to ThirdParty/glad_generated/")
    message(WARNING "  GLEW: Download from https://github.com/nigels-com/glew")
    message(WARNING "  OpenGL backend will use system headers (limited functionality)")
    
    # Create dummy target
    add_library(opengl_loader INTERFACE)
    set(OPENGL_LOADER_TARGET opengl_loader PARENT_SCOPE)
    set(OPENGL_LOADER_INCLUDE_DIRS "" PARENT_SCOPE)
    set(OPENGL_LOADER_TYPE "NONE" PARENT_SCOPE)
endif()

# Export for backward compatibility
if(OPENGL_LOADER_TYPE STREQUAL "GLEW")
    set(GLEW_TARGET ${OPENGL_LOADER_TARGET} PARENT_SCOPE)
    set(GLEW_INCLUDE_DIRS ${OPENGL_LOADER_INCLUDE_DIRS} PARENT_SCOPE)
endif()
