# Third-Party Dependencies

This directory contains third-party libraries used by the engine.

## Structure

```
ThirdParty/
├── bullet3/          # Bullet Physics 3 (double precision)
├── imgui/            # Dear ImGui (UI library)
├── CMakeLists.txt    # CMake configuration for all third-party libraries
└── README.md         # This file
```

## Dependencies

### Renderer Libraries

#### OpenGL
- **Windows**: Provided by Windows SDK (opengl32.lib)
- **Linux**: Install via `sudo apt-get install libgl1-mesa-dev`
- **macOS**: System framework (OpenGL.framework)
- **Status**: ✅ Auto-detected by CMake

#### DirectX (Windows only)
- **D3D11/D3D12**: Provided by Windows SDK
- **Libraries**: `d3d11.lib`, `d3d12.lib`, `dxgi.lib`, `d3dcompiler.lib`
- **Installation**: Via Visual Studio Installer → Windows SDK component
- **Status**: ✅ Auto-detected by CMake (Windows)

#### Vulkan (Optional)
- **Download**: https://vulkan.lunarg.com/sdk/home
- **Version**: 1.3.x or later recommended
- **Setup**: Install SDK and set `VULKAN_SDK` environment variable
- **Status**: ⚠️ Optional, auto-detected if installed

#### Shaderc (Optional, for SPIR-V compilation)
- **Windows**: `vcpkg install shaderc:x64-windows`
- **Linux**: `sudo apt-get install libshaderc-dev`
- **macOS**: `brew install shaderc`
- **Status**: ⚠️ Optional, for Vulkan shader compilation

**Setup Scripts**:
- Windows: `setup_renderer_dependencies.ps1`
- Linux/macOS: `setup_renderer_dependencies.sh`

### Bullet Physics 3

**Version**: 3.25 or later  
**License**: zlib License  
**Purpose**: Physics simulation engine with double precision support

**Configuration**:
- Double precision mode enabled
- All Bullet libraries compiled as static libraries
- Custom collision dispatcher for MonoBehaviour event integration

**Integration**:
- Added as git submodule or downloaded manually
- Built via CMake with double precision configuration
- Linked to Engine/Systems/Physics module

### Dear ImGui

**Version**: Latest (from https://github.com/ocornut/imgui)  
**License**: MIT License  
**Purpose**: Immediate mode GUI library for Unity-style editor interface

**Configuration**:
- Core ImGui library (imgui.cpp, imgui_draw.cpp, etc.)
- OpenGL3 backend (imgui_impl_opengl3.cpp)
- Win32 platform backend (imgui_impl_win32.cpp) for Windows
- Docking support enabled

**Integration**:
- Added as git submodule or downloaded manually
- Built as static library via CMake
- Linked to Engine/UI module

## Quick Setup

### Automated Setup (Recommended)

**Windows**:
```powershell
cd ThirdParty
.\download_dependencies.ps1
.\setup_renderer_dependencies.ps1
```

**Linux/macOS**:
```bash
cd ThirdParty
chmod +x download_dependencies.sh setup_renderer_dependencies.sh
./download_dependencies.sh
./setup_renderer_dependencies.sh
```

### Manual Setup Instructions

### Option 1: Git Submodule (Recommended)

```bash
# Add Bullet Physics as submodule
git submodule add https://github.com/bulletphysics/bullet3.git bullet3

# Add ImGui as submodule
git submodule add https://github.com/ocornut/imgui.git imgui

# Initialize all submodules
git submodule update --init --recursive
```

### Option 2: Manual Download

**Bullet Physics**:
1. Download Bullet Physics 3.25+ from: https://github.com/bulletphysics/bullet3
2. Extract to `ThirdParty/bullet3/`
3. Ensure the directory structure is:
   ```
   ThirdParty/bullet3/
   ├── src/
   ├── examples/
   ├── CMakeLists.txt
   └── ...
   ```

**ImGui**:
1. Download ImGui from: https://github.com/ocornut/imgui
2. Extract to `ThirdParty/imgui/`
3. Ensure the directory structure is:
   ```
   ThirdParty/imgui/
   ├── imgui.h
   ├── imgui.cpp
   ├── imgui_draw.cpp
   ├── imgui_widgets.cpp
   ├── imgui_tables.cpp
   ├── backends/
   │   ├── imgui_impl_opengl3.h
   │   ├── imgui_impl_opengl3.cpp
   │   ├── imgui_impl_win32.h
   │   └── imgui_impl_win32.cpp
   └── ...
   ```

## Building

Third-party dependencies are automatically built when building the engine via CMake.

To build manually:

```bash
cd ThirdParty
cmake -B build -S .
cmake --build build
```

## License Notes

All third-party libraries maintain their original licenses. See each library's directory for license information.
