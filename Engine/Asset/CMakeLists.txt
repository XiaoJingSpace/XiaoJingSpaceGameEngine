cmake_minimum_required(VERSION 3.15)

# Asset module
add_library(EngineAsset STATIC
    Asset.cpp
    AssetManager.cpp
    TextureTypes.h
    TextureAsset.cpp
    TextureImporter.cpp
    TextureManager.cpp
    ShaderAsset.cpp
    ShaderLabParser.cpp
    ShaderCompiler.cpp
    Material.cpp
    AnimationClip.cpp
    TimelineAsset.cpp
    PrefabAsset.cpp
    PrefabVariant.cpp
    PrefabManager.cpp
    AssetDatabase.cpp
    AudioClip.cpp
    AudioImporter.cpp
    MeshAsset.cpp
    ModelImporter.cpp
    AssetBundle.cpp
    AssetBundleManager.cpp
)

target_include_directories(EngineAsset PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../Core
    ${CMAKE_CURRENT_SOURCE_DIR}/../Renderer
    ${CMAKE_CURRENT_SOURCE_DIR}/../Application
    ${CMAKE_CURRENT_SOURCE_DIR}/../Platform
)

target_link_libraries(EngineAsset PRIVATE
    EngineCore
    EngineRenderer
    EngineApplication
    EnginePlatform
)

# Platform-specific libraries for shader compilation
if(WIN32)
    # D3DCompiler library for HLSL compilation
    # This is part of Windows SDK, should be available by default
    target_link_libraries(EngineAsset PRIVATE
        d3dcompiler
    )
    message(STATUS "EngineAsset: Linked with d3dcompiler.lib for HLSL compilation")
endif()

# Optional: Shaderc library for SPIR-V compilation
# Check if shaderc is available (from ThirdParty/CMakeLists.txt)
if(DEFINED SHADERC_AVAILABLE AND SHADERC_AVAILABLE)
    find_package(shaderc QUIET)
    if(shaderc_FOUND)
        target_link_libraries(EngineAsset PRIVATE shaderc::shaderc)
        target_compile_definitions(EngineAsset PRIVATE SHADERC_AVAILABLE)
        message(STATUS "EngineAsset: Linked with shaderc for SPIR-V compilation")
    endif()
else()
    # Try to find shaderc anyway
    find_package(shaderc QUIET)
    if(shaderc_FOUND)
        target_link_libraries(EngineAsset PRIVATE shaderc::shaderc)
        target_compile_definitions(EngineAsset PRIVATE SHADERC_AVAILABLE)
        message(STATUS "EngineAsset: Linked with shaderc for SPIR-V compilation")
    else()
        message(STATUS "EngineAsset: shaderc not found - SPIR-V compilation will use fallback")
        message(STATUS "  Install via: vcpkg install shaderc (Windows)")
        message(STATUS "  or: sudo apt-get install libshaderc-dev (Linux)")
        message(STATUS "  or: brew install shaderc (macOS)")
    endif()
endif()

# Optional: Glslang library for SPIR-V compilation
# Alternative to shaderc
# find_package(glslang QUIET)
# if(glslang_FOUND)
#     target_link_libraries(EngineAsset PRIVATE glslang::glslang)
#     target_compile_definitions(EngineAsset PRIVATE GLSLANG_AVAILABLE)
#     message(STATUS "EngineAsset: Linked with glslang for SPIR-V compilation")
# endif()

# zlib for compression
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
    target_link_libraries(EngineAsset PRIVATE ZLIB::ZLIB)
    target_compile_definitions(EngineAsset PRIVATE ZLIB_AVAILABLE)
    message(STATUS "EngineAsset: Linked with zlib for compression")
else()
    message(WARNING "EngineAsset: zlib not found - compression will use fallback")
    message(WARNING "  Install via: vcpkg install zlib (Windows)")
    message(WARNING "  or: sudo apt-get install zlib1g-dev (Linux)")
    message(WARNING "  or: brew install zlib (macOS)")
endif()

# Windows Compression API (for LZMA)
if(WIN32)
    target_link_libraries(EngineAsset PRIVATE cabinet)  # For Compression API
endif()

# C++17 required
target_compile_features(EngineAsset PUBLIC cxx_std_17)
