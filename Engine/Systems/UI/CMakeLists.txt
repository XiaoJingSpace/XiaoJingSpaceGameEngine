# UI System
set(UI_SOURCES
    Canvas.cpp
    RectTransform.cpp
    EventSystem.cpp
    GraphicRaycaster.cpp
    CanvasRenderer.cpp
    Image.cpp
    Text.cpp
    Button.cpp
    InputField.cpp
    Slider.cpp
    Toggle.cpp
    ScrollView.cpp
    Panel.cpp
    HorizontalLayoutGroup.cpp
    VerticalLayoutGroup.cpp
    GridLayoutGroup.cpp
    UIRenderSystem.cpp
    TextMeshPro/FontAsset.cpp
    TextMeshPro/Material.cpp
    TextMeshPro/RichTextParser.cpp
    TextMeshPro/TextMeshPro.cpp
)

set(UI_HEADERS
    Canvas.h
    RectTransform.h
    EventSystem.h
    GraphicRaycaster.h
    CanvasRenderer.h
    Image.h
    Text.h
    Button.h
    InputField.h
    Slider.h
    Toggle.h
    ScrollView.h
    Panel.h
    HorizontalLayoutGroup.h
    VerticalLayoutGroup.h
    GridLayoutGroup.h
    UIRenderSystem.h
    TextMeshPro/FontAsset.h
    TextMeshPro/Material.h
    TextMeshPro/RichTextParser.h
    TextMeshPro/TextMeshPro.h
)

add_library(EngineUI SYSTEM ${UI_SOURCES} ${UI_HEADERS})

target_include_directories(EngineUI PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Core
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Systems
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Platform
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Renderer
)

target_link_libraries(EngineUI PUBLIC
    EngineCore
    EngineSystems
)

# Link against ImGui library
if(TARGET imgui)
    target_link_libraries(EngineUI PUBLIC
        imgui
    )
    
    # Include ImGui headers
    if(IMGUI_INCLUDE_DIRS)
        target_include_directories(EngineUI PUBLIC
            ${IMGUI_INCLUDE_DIRS}
        )
    endif()
    
    message(STATUS "EngineUI (Systems) linked with ImGui")
else()
    message(WARNING "ImGui target not found - EngineUI (Systems) may not compile")
endif()
