cmake_minimum_required(VERSION 3.15)

# Audio module
add_library(EngineAudio STATIC
    AudioSource.cpp
    AudioListener.cpp
    AudioManager.cpp
)

target_include_directories(EngineAudio PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Asset
)

target_link_libraries(EngineAudio PRIVATE
    EngineCore
    EngineAsset
)

# C++17 required
target_compile_features(EngineAudio PUBLIC cxx_std_17)

# TODO: Link OpenAL library when available
# find_package(OpenAL)
# if(OpenAL_FOUND)
#     target_link_libraries(EngineAudio PRIVATE OpenAL::OpenAL)
# endif()
