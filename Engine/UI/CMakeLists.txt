cmake_minimum_required(VERSION 3.15)

# UI Library
add_library(EngineUI STATIC
    Editor/EditorAPI.h
    Editor/EditorAPI.cpp
    Editor/SelectionManager.h
    Editor/SelectionManager.cpp
    Editor/HierarchyPanel.h
    Editor/HierarchyPanel.cpp
    Editor/InspectorPanel.h
    Editor/InspectorPanel.cpp
    Editor/ConsolePanel.h
    Editor/ConsolePanel.cpp
    Editor/ProjectPanel.h
    Editor/ProjectPanel.cpp
    Editor/SceneViewPanel.h
    Editor/SceneViewPanel.cpp
    Editor/GameViewPanel.h
    Editor/GameViewPanel.cpp
    Editor/Toolbar.h
    Editor/Toolbar.cpp
    Editor/MenuBar.h
    Editor/MenuBar.cpp
    Editor/EditorWindow.h
    Editor/EditorWindow.cpp
    Editor/Gizmo.h
    Editor/Gizmo.cpp
    Editor/LayoutManager.h
    Editor/LayoutManager.cpp
    Editor/UndoSystem.h
    Editor/UndoSystem.cpp
    Editor/ShortcutManager.h
    Editor/ShortcutManager.cpp
    Editor/FileOperations.h
    Editor/FileOperations.cpp
    Editor/AssetPreview.h
    Editor/AssetPreview.cpp
    Editor/ClipboardManager.h
    Editor/ClipboardManager.cpp
    Editor/PropertyEditor.h
    Editor/PropertyEditor.cpp
    Editor/UndoCommands.h
    Editor/UndoCommands.cpp
    Editor/Windows/AboutWindow.h
    Editor/Windows/AboutWindow.cpp
    Editor/Windows/SettingsWindow.h
    Editor/Windows/SettingsWindow.cpp
    Editor/Windows/PreferencesWindow.h
    Editor/Windows/PreferencesWindow.cpp
    Editor/Windows/AssetBrowserWindow.h
    Editor/Windows/AssetBrowserWindow.cpp
    Editor/Windows/AnimationWindow.h
    Editor/Windows/AnimationWindow.cpp
    Editor/Windows/AnimatorWindow.h
    Editor/Windows/AnimatorWindow.cpp
    Editor/Windows/TimelineWindow.h
    Editor/Windows/TimelineWindow.cpp
    Editor/Windows/PrefabModeWindow.h
    Editor/Windows/PrefabModeWindow.cpp
    Editor/Windows/ProfilerWindow.h
    Editor/Windows/ProfilerWindow.cpp
    Editor/Windows/ShaderEditorWindow.h
    Editor/Windows/ShaderEditorWindow.cpp
    Editor/Windows/LightingWindow.h
    Editor/Windows/LightingWindow.cpp
    Editor/Windows/AudioMixerWindow.h
    Editor/Windows/AudioMixerWindow.cpp
    Editor/Windows/PackageManagerWindow.h
    Editor/Windows/PackageManagerWindow.cpp
    Editor/Windows/AssetBundleWindow.h
    Editor/Windows/AssetBundleWindow.cpp
    Editor/AnimationCurveEditor.h
    Editor/AnimationCurveEditor.cpp
    Editor/StateMachineEditor.h
    Editor/StateMachineEditor.cpp
    Editor/TimelineEditor.h
    Editor/TimelineEditor.cpp
    Editor/ShaderGraphEditor.h
    Editor/ShaderGraphEditor.cpp
    Editor/ProfilerDataCollector.h
    Editor/ProfilerDataCollector.cpp
    Editor/VersionControl.h
    Editor/VersionControl.cpp
    Editor/BuildSettings/BuildSettingsPanel.h
    Editor/BuildSettings/BuildSettingsPanel.cpp
    Editor/IconManager.h
    Editor/IconManager.cpp
    Editor/ImGuizmoWrapper.h
    Editor/ImGuizmoWrapper.cpp
    Editor/AssetTagManager.h
    Editor/AssetTagManager.cpp
    Editor/EditorUtility.h
    Editor/EditorUtility.cpp
    Editor/SerializedObject.h
    Editor/SerializedObject.cpp
    Editor/MenuItemRegistry.h
    Editor/MenuItemRegistry.cpp
    Editor/Gizmos.h
    Editor/Gizmos.cpp
    Editor/ThemeManager.h
    Editor/ThemeManager.cpp
    Editor/EditorPrefs.h
    Editor/EditorPrefs.cpp
    Editor/FileDialog.h
    Editor/FileDialog.cpp
    Editor/PropertyDrawer.h
    Editor/PropertyDrawer.cpp
    Editor/Handles.h
    Editor/Handles.cpp
    Editor/ScriptableObjectEditor.h
    Editor/ScriptableObjectEditor.cpp
    Editor/EditorUI.h
    Editor/EditorUI.cpp
    ImGuiIntegration/ImGuiRenderer.h
    ImGuiIntegration/ImGuiRenderer.cpp
    UI.h
)

target_include_directories(EngineUI PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Link against Core Engine and Renderer
target_link_libraries(EngineUI PUBLIC
    EngineCore
    EngineRenderer
    EngineInput
    EngineBuild
    EnginePlatform
    EngineAsset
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
    
    message(STATUS "EngineUI linked with ImGui")
else()
    message(WARNING "ImGui target not found - EngineUI may not compile")
endif()

# Link against ImGuizmo library
if(TARGET imguizmo)
    target_link_libraries(EngineUI PUBLIC
        imguizmo
    )
    
    # Include ImGuizmo headers
    if(IMGUIZMO_INCLUDE_DIRS)
        target_include_directories(EngineUI PUBLIC
            ${IMGUIZMO_INCLUDE_DIRS}
        )
    endif()
    
    message(STATUS "EngineUI linked with ImGuizmo")
else()
    message(WARNING "ImGuizmo target not found - Gizmo will use fallback implementation")
endif()

# C++17 required
target_compile_features(EngineUI PUBLIC cxx_std_17)
