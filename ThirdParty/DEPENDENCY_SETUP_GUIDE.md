# 依赖库部署完整指南

## 概述

本指南说明如何下载和配置引擎所需的所有第三方依赖库。

## 快速开始

### Windows
```powershell
cd ThirdParty
.\download_dependencies.ps1      # 下载Bullet Physics和ImGui
.\setup_renderer_dependencies.ps1 # 配置渲染库依赖
```

### Linux/macOS
```bash
cd ThirdParty
chmod +x download_dependencies.sh setup_renderer_dependencies.sh
./download_dependencies.sh      # 下载Bullet Physics和ImGui
./setup_renderer_dependencies.sh # 配置渲染库依赖
```

## 依赖分类

### 1. 核心依赖（必需）

#### Bullet Physics 3
- **用途**: 物理模拟引擎
- **下载**: 自动下载脚本或git submodule
- **状态**: ✅ 已配置

#### Dear ImGui
- **用途**: UI库（编辑器界面）
- **下载**: 自动下载脚本或git submodule
- **状态**: ✅ 已配置

### 2. 渲染库依赖

#### OpenGL
- **Windows**: Windows SDK提供（opengl32.lib）
- **Linux**: `sudo apt-get install libgl1-mesa-dev`
- **macOS**: 系统框架（OpenGL.framework）
- **状态**: ✅ 自动检测

#### DirectX (Windows)
- **D3D11/D3D12**: Windows SDK提供
- **安装**: Visual Studio Installer → Windows SDK组件
- **库**: `d3d11.lib`, `d3d12.lib`, `dxgi.lib`, `d3dcompiler.lib`
- **状态**: ✅ 自动检测（Windows）

#### Vulkan (可选)
- **下载**: https://vulkan.lunarg.com/sdk/home
- **Windows**: 下载安装包，设置 `VULKAN_SDK` 环境变量
- **Linux**: `sudo apt-get install vulkan-tools libvulkan-dev`
- **macOS**: 下载DMG安装包
- **状态**: ⚠️ 可选，自动检测

#### Shaderc (可选)
- **用途**: SPIR-V编译器（Vulkan shader编译）
- **Windows**: `vcpkg install shaderc:x64-windows`
- **Linux**: `sudo apt-get install libshaderc-dev`
- **macOS**: `brew install shaderc`
- **状态**: ⚠️ 可选，用于Vulkan后端

## 详细安装步骤

### Windows平台

#### 1. Windows SDK (DirectX + OpenGL)
1. 打开 Visual Studio Installer
2. 点击"修改"
3. 选择"单个组件"
4. 搜索并勾选：
   - Windows 10/11 SDK (最新版本)
   - Windows SDK for Desktop C++ (x86 and x64)
5. 点击"修改"完成安装

#### 2. Vulkan SDK
1. 访问: https://vulkan.lunarg.com/sdk/home#windows
2. 下载最新版本安装包
3. 运行安装程序
4. 设置环境变量：
   ```powershell
   [System.Environment]::SetEnvironmentVariable("VULKAN_SDK", "C:\VulkanSDK\<version>", "User")
   ```
5. 重启终端或重新加载环境变量

#### 3. Shaderc (可选)
```powershell
# 如果使用vcpkg
vcpkg install shaderc:x64-windows

# 设置CMake工具链
cmake -DCMAKE_TOOLCHAIN_FILE=<vcpkg_path>/scripts/buildsystems/vcpkg.cmake ..
```

### Linux平台

#### 1. OpenGL
```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install libgl1-mesa-dev libglu1-mesa-dev

# Fedora/RHEL
sudo yum install mesa-libGL-devel mesa-libGLU-devel
```

#### 2. Vulkan SDK
```bash
# 方法1: 系统包管理器
sudo apt-get install vulkan-tools libvulkan-dev

# 方法2: LunarG SDK (推荐)
wget https://vulkan.lunarg.com/sdk/latest/linux/vulkan-sdk.tar.gz
tar -xzf vulkan-sdk.tar.gz
export VULKAN_SDK=$PWD/vulkan-sdk/<version>
export PATH=$VULKAN_SDK/bin:$PATH

# 添加到 ~/.bashrc
echo 'export VULKAN_SDK=<path>/vulkan-sdk/<version>' >> ~/.bashrc
echo 'export PATH=$VULKAN_SDK/bin:$PATH' >> ~/.bashrc
```

#### 3. Shaderc
```bash
sudo apt-get install libshaderc-dev
```

### macOS平台

#### 1. OpenGL
- 系统自带，无需安装

#### 2. Vulkan SDK
1. 访问: https://vulkan.lunarg.com/sdk/home#mac
2. 下载DMG安装包
3. 运行安装程序
4. 设置环境变量：
   ```bash
   export VULKAN_SDK=$HOME/VulkanSDK/<version>/macOS
   export PATH=$VULKAN_SDK/bin:$PATH
   ```

#### 3. Shaderc
```bash
brew install shaderc
```

## 验证安装

### Windows
```powershell
# 检查Windows SDK
dir "${env:ProgramFiles(x86)}\Windows Kits\10\Include"

# 检查Vulkan
echo $env:VULKAN_SDK
vulkaninfo

# 检查Shaderc (如果安装了vcpkg)
vcpkg list | findstr shaderc
```

### Linux
```bash
# 检查OpenGL
ldconfig -p | grep GL

# 检查Vulkan
echo $VULKAN_SDK
vulkaninfo

# 检查Shaderc
pkg-config --modversion shaderc
```

### macOS
```bash
# 检查OpenGL
ls /System/Library/Frameworks/OpenGL.framework

# 检查Vulkan
echo $VULKAN_SDK
vulkaninfo

# 检查Shaderc
brew list shaderc
```

## CMake配置

所有依赖在CMake中自动检测和配置：

- **OpenGL**: `find_package(OpenGL)` - 必需
- **DirectX**: Windows平台自动链接 - 必需（Windows）
- **Vulkan**: `find_package(Vulkan QUIET)` - 可选
- **Shaderc**: `find_package(shaderc QUIET)` - 可选

## 故障排除

### Windows SDK未找到
- 确保安装了Visual Studio 2019/2022
- 在Visual Studio Installer中安装Windows SDK组件
- 检查注册表: `HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Microsoft\Windows Kits\Installed Roots`

### Vulkan未找到
- 下载并安装Vulkan SDK
- 设置 `VULKAN_SDK` 环境变量
- 确保GPU驱动支持Vulkan（更新显卡驱动）

### Shaderc未找到
- 使用vcpkg安装（Windows）
- 使用系统包管理器（Linux/macOS）
- 或从源码编译: https://github.com/google/shaderc

### OpenGL未找到 (Linux)
- 安装mesa开发库
- 确保GPU驱动已安装

## 环境变量

### Windows
```powershell
# Vulkan SDK
[System.Environment]::SetEnvironmentVariable("VULKAN_SDK", "C:\VulkanSDK\<version>", "User")

# vcpkg (如果使用)
[System.Environment]::SetEnvironmentVariable("VCPKG_ROOT", "C:\vcpkg", "User")
```

### Linux/macOS
```bash
# 添加到 ~/.bashrc 或 ~/.zshrc
export VULKAN_SDK=/opt/vulkan-sdk/<version>
export PATH=$VULKAN_SDK/bin:$PATH

# vcpkg (如果使用)
export VCPKG_ROOT=$HOME/vcpkg
```

## 下一步

配置完依赖后：
1. 运行CMake配置: `cmake -B build -S .`
2. 检查CMake输出，确认所有依赖都被找到
3. 编译引擎: `cmake --build build`

## 参考链接

- Bullet Physics: https://github.com/bulletphysics/bullet3
- ImGui: https://github.com/ocornut/imgui
- Vulkan SDK: https://vulkan.lunarg.com/sdk/home
- Shaderc: https://github.com/google/shaderc
- Windows SDK: https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/
- vcpkg: https://github.com/Microsoft/vcpkg
