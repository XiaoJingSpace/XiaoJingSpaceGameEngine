# ImGui Integration Guide

## Overview

The engine uses [Dear ImGui](https://github.com/ocornut/imgui) as the UI library for the Unity-style editor interface. ImGui is integrated as a third-party dependency and provides the foundation for all editor panels.

## Architecture

```
┌─────────────────────────────────────────┐
│      Application Layer                  │
│  - EditorUI (Unity-style panels)        │
└──────────────┬──────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────┐
│      ImGuiRenderer                      │
│  - ImGui initialization                 │
│  - Backend integration (OpenGL/Vulkan)  │
│  - Input handling                      │
└──────────────┬──────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────┐
│      Dear ImGui (Third-Party)           │
│  - Core UI library                      │
│  - Immediate mode GUI                   │
│  - Docking support                      │
└──────────────┬──────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────┐
│      Render Backend                     │
│  - OpenGL / Vulkan / DirectX           │
└─────────────────────────────────────────┘
```

## Setup

### Option 1: Git Submodule (Recommended)

```bash
cd ThirdParty
git submodule add https://github.com/ocornut/imgui.git imgui
git submodule update --init --recursive
```

### Option 2: Manual Download

1. Download ImGui from: https://github.com/ocornut/imgui
2. Extract to `ThirdParty/imgui/`
3. Ensure the directory structure includes:
   - `imgui.h`, `imgui.cpp`, `imgui_draw.cpp`, `imgui_widgets.cpp`, `imgui_tables.cpp`
   - `backends/imgui_impl_opengl3.h` and `imgui_impl_opengl3.cpp`
   - `backends/imgui_impl_win32.h` and `imgui_impl_win32.cpp` (Windows)

## Build Configuration

ImGui is automatically configured in `ThirdParty/CMakeLists.txt`:

- **Core files**: imgui.cpp, imgui_draw.cpp, imgui_widgets.cpp, imgui_tables.cpp
- **Backend**: imgui_impl_opengl3.cpp (OpenGL renderer)
- **Platform**: imgui_impl_win32.cpp (Windows platform)

The library is built as a static library (`imgui`) and linked to `EngineUI`.

## Usage

### Initialization

ImGui is initialized automatically by `ImGuiRenderer` when the Application starts:

```cpp
// In Application::InitializeSubsystems()
m_imguiRenderer = std::make_unique<UI::ImGuiRenderer>();
m_imguiRenderer->Initialize(m_renderAPI.get(), windowHandle);
```

### Rendering Loop

```cpp
// In Application::Render()
// 1. Begin ImGui frame
m_imguiRenderer->NewFrame();

// 2. Render editor UI (uses ImGui internally)
m_editorUI->Render();

// 3. Render ImGui draw data
m_imguiRenderer->Render();
```

### Editor Panels

All editor panels use ImGui for rendering:

- **HierarchyPanel**: Uses `ImGui::TreeNode`, `ImGui::Selectable`
- **InspectorPanel**: Uses `ImGui::InputFloat`, `ImGui::DragFloat3`
- **ConsolePanel**: Uses `ImGui::Text`, `ImGui::TextColored`
- **ProjectPanel**: Uses `ImGui::BeginChild`, file browser widgets
- **SceneViewPanel**: Uses ImGui for toolbar, integrates with 3D viewport
- **GameViewPanel**: Uses ImGui for resolution controls

## Features

### Docking Support

ImGui docking is enabled for Unity-style dockable panels:

```cpp
ImGuiIO& io = ImGui::GetIO();
io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
```

### Platform Backends

- **Windows**: Uses `imgui_impl_win32.cpp` for window and input handling
- **OpenGL**: Uses `imgui_impl_opengl3.cpp` for rendering (GLSL 330)

### Input Handling

Input events are forwarded to ImGui through `ImGuiRenderer`:

```cpp
m_imguiRenderer->HandleMouseButton(button, pressed);
m_imguiRenderer->HandleMouseMove(x, y);
m_imguiRenderer->HandleKey(key, pressed);
```

## Unity-Style Editor

The editor UI follows Unity's design patterns:

- **Dockable windows**: Panels can be docked, undocked, and rearranged
- **Menu bar**: File, Edit, GameObject, Component, Window, Help menus
- **Toolbar**: Play/Pause/Stop controls, layer selector
- **Hierarchy**: Scene object tree with search
- **Inspector**: Component property editing
- **Project**: Asset browser with folder tree
- **Console**: Log output with filtering

## Extending ImGui

To add new ImGui widgets or features:

1. **Add to ImGuiRenderer**: Extend `ImGuiRenderer` for new backend support
2. **Use in Panels**: Call ImGui functions directly in panel `Render()` methods
3. **Custom Widgets**: Create reusable ImGui widget functions

## References

- [Dear ImGui GitHub](https://github.com/ocornut/imgui)
- [ImGui Documentation](https://github.com/ocornut/imgui/blob/master/docs/README.md)
- [ImGui Examples](https://github.com/ocornut/imgui/tree/master/examples)
