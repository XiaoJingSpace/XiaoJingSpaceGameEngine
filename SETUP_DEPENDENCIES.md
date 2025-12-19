# 依赖库部署快速指南

## 一键部署（推荐）

### Windows
```powershell
cd ThirdParty
.\download_dependencies.ps1           # 下载Bullet Physics和ImGui
.\setup_renderer_dependencies.ps1     # 配置OpenGL/DirectX/Vulkan
```

### Linux/macOS
```bash
cd ThirdParty
chmod +x *.sh
./download_dependencies.sh           # 下载Bullet Physics和ImGui
./setup_renderer_dependencies.sh     # 配置OpenGL/Vulkan
```

## 依赖清单

### ✅ 必需依赖（自动下载）
- **Bullet Physics 3** - 物理引擎
- **Dear ImGui** - UI库

### ✅ 系统依赖（自动检测）
- **OpenGL** - Windows SDK / Linux mesa / macOS系统框架
- **DirectX** - Windows SDK（Windows平台）

### ⚠️ 可选依赖（需要手动安装）
- **Vulkan SDK** - Vulkan后端支持
  - Windows: https://vulkan.lunarg.com/sdk/home#windows
  - Linux: `sudo apt-get install vulkan-tools libvulkan-dev`
  - macOS: https://vulkan.lunarg.com/sdk/home#mac
  
- **Shaderc** - SPIR-V编译（Vulkan shader）
  - Windows: `vcpkg install shaderc:x64-windows`
  - Linux: `sudo apt-get install libshaderc-dev`
  - macOS: `brew install shaderc`

## 详细文档

- **完整部署指南**: `ThirdParty/DEPENDENCY_SETUP_GUIDE.md`
- **渲染库依赖**: `ThirdParty/RENDERER_DEPENDENCIES.md`
- **Shader编译依赖**: `Engine/Asset/SHADER_COMPILATION_DEPENDENCIES.md`

## 验证安装

运行CMake配置，检查输出：
```bash
cmake -B build -S .
```

应该看到：
- ✅ Found Bullet Physics at: ...
- ✅ Found ImGui at: ...
- ✅ OpenGL found: ...
- ✅ DirectX backend enabled (Windows)
- ✅ Vulkan SDK found (如果安装了)
- ✅ Shaderc found (如果安装了)

## 故障排除

如果某个依赖未找到，请参考：
- `ThirdParty/DEPENDENCY_SETUP_GUIDE.md` - 详细安装步骤
- `ThirdParty/RENDERER_DEPENDENCIES.md` - 渲染库特定说明
