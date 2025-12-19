# 渲染库依赖部署指南

## 概述

引擎支持多种渲染后端，需要相应的库和SDK：

1. **OpenGL** - 系统库 + GLAD/GLEW加载器
2. **DirectX** - Windows SDK (D3D11/D3D12)
3. **Vulkan** - Vulkan SDK
4. **Shaderc** - SPIR-V编译器（可选）

## 依赖说明

### OpenGL

#### Windows
- **状态**: ✅ 系统自带
- **库**: `opengl32.lib` (Windows SDK)
- **加载器**: 需要GLAD或GLEW
- **配置**: CMake自动查找OpenGL

#### Linux
- **安装**: 
  ```bash
  sudo apt-get install libgl1-mesa-dev libglu1-mesa-dev
  # 或
  sudo yum install mesa-libGL-devel mesa-libGLU-devel
  ```

#### macOS
- **状态**: ✅ 系统自带
- **库**: OpenGL.framework
- **配置**: CMake自动查找

### DirectX (Windows)

#### D3D11/D3D12
- **状态**: ✅ Windows SDK提供
- **库**: `d3d11.lib`, `d3d12.lib`, `dxgi.lib`, `d3dcompiler.lib`
- **来源**: Windows SDK (随Visual Studio安装)
- **版本要求**: Windows 10 SDK (10.0.17763.0或更高)
- **配置**: CMake自动链接

#### 安装Windows SDK
1. 安装Visual Studio 2019/2022
2. 在安装器中选择"Windows 10/11 SDK"
3. 或单独下载: https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/

### Vulkan

#### Windows
- **下载**: https://vulkan.lunarg.com/sdk/home#windows
- **版本**: 1.3.x或更高
- **安装路径**: 默认 `C:\VulkanSDK\<version>`
- **环境变量**: `VULKAN_SDK` 应指向SDK目录
- **库**: `vulkan-1.lib`, `VkLayer_*.dll`

#### Linux
- **安装**:
  ```bash
  # Ubuntu/Debian
  sudo apt-get install vulkan-tools libvulkan-dev
  
  # 或下载LunarG SDK
  wget https://vulkan.lunarg.com/sdk/latest/linux/vulkan-sdk.tar.gz
  tar -xzf vulkan-sdk.tar.gz
  export VULKAN_SDK=$PWD/vulkan-sdk/<version>
  ```

#### macOS
- **下载**: https://vulkan.lunarg.com/sdk/home#mac
- **安装**: 运行安装包，设置环境变量

### Shaderc (SPIR-V编译)

#### Windows (vcpkg)
```powershell
vcpkg install shaderc:x64-windows
```

#### Linux
```bash
# Ubuntu/Debian
sudo apt-get install libshaderc-dev

# 或从源码编译
git clone https://github.com/google/shaderc.git
cd shaderc
./utils/git-sync-deps
cmake -B build -S .
cmake --build build
```

#### macOS
```bash
brew install shaderc
```

## 自动部署脚本

使用 `setup_renderer_dependencies.ps1` (Windows) 或 `setup_renderer_dependencies.sh` (Linux/macOS) 自动下载和配置。

## 验证安装

### OpenGL
```bash
# Windows: 检查opengl32.lib是否存在
dir "%ProgramFiles(x86)%\Windows Kits\10\Lib\*\um\x64\opengl32.lib"

# Linux: 检查库文件
ldconfig -p | grep GL
```

### DirectX
```bash
# Windows: 检查Windows SDK
dir "%ProgramFiles(x86)%\Windows Kits\10\Include"
dir "%ProgramFiles(x86)%\Windows Kits\10\Lib"
```

### Vulkan
```bash
# 检查Vulkan SDK
echo $VULKAN_SDK  # Linux/macOS
echo %VULKAN_SDK%  # Windows

# 验证安装
vulkaninfo  # 应该显示GPU信息
```

### Shaderc
```bash
# 检查shaderc
shaderc --version
```

## CMake配置

所有依赖在 `Engine/Renderer/CMakeLists.txt` 中自动配置：

- OpenGL: `find_package(OpenGL REQUIRED)`
- DirectX: Windows平台自动链接
- Vulkan: `find_package(Vulkan QUIET)` (可选)
- Shaderc: 在 `Engine/Asset/CMakeLists.txt` 中可选配置

## 故障排除

### OpenGL未找到
- **Windows**: 确保安装了Windows SDK
- **Linux**: 安装mesa开发库
- **macOS**: 系统自带，无需额外安装

### DirectX未找到
- 确保安装了Windows SDK 10.0.17763.0或更高版本
- 检查Visual Studio安装器中的Windows SDK组件

### Vulkan未找到
- 下载并安装Vulkan SDK
- 设置 `VULKAN_SDK` 环境变量
- 确保GPU驱动支持Vulkan

### Shaderc未找到
- 使用vcpkg安装（Windows）
- 或使用系统包管理器（Linux/macOS）
- 或从源码编译
