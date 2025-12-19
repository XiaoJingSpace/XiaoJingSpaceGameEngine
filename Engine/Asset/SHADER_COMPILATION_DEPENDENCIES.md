# Shader编译依赖说明

## 概述

Shader编译系统支持多种后端，需要不同的依赖库：

1. **HLSL编译** (DirectX) - 需要 D3DCompiler
2. **GLSL编译** (OpenGL) - 运行时编译，无需额外依赖
3. **SPIR-V编译** (Vulkan) - 需要 shaderc 或 glslang

## 依赖配置

### Windows平台

#### D3DCompiler (HLSL编译)
- **状态**: ✅ 已配置
- **库**: `d3dcompiler.lib`
- **来源**: Windows SDK (随Visual Studio安装)
- **配置**: 在 `Engine/Asset/CMakeLists.txt` 中自动链接
- **使用**: `#pragma comment(lib, "d3dcompiler.lib")` 在代码中自动链接

#### DirectX库
- **状态**: ✅ 已配置
- **库**: `dxgi.lib`, `d3d11.lib`, `d3d12.lib`
- **配置**: 在 `Engine/Renderer/CMakeLists.txt` 中链接

### SPIR-V编译 (Vulkan)

#### Shaderc (推荐)
- **状态**: ⚠️ 可选，未集成
- **库**: `shaderc::shaderc`
- **安装**: 
  ```bash
  # 使用vcpkg
  vcpkg install shaderc
  
  # 或从源码编译
  git clone https://github.com/google/shaderc.git
  ```
- **集成**: 取消注释 `Engine/Asset/CMakeLists.txt` 中的 shaderc 查找代码
- **优势**: Google维护，API简洁，性能好

#### Glslang (替代方案)
- **状态**: ⚠️ 可选，未集成
- **库**: `glslang::glslang`
- **安装**: 
  ```bash
  # 使用vcpkg
  vcpkg install glslang
  
  # 或从源码编译
  git clone https://github.com/KhronosGroup/glslang.git
  ```
- **集成**: 取消注释 `Engine/Asset/CMakeLists.txt` 中的 glslang 查找代码
- **优势**: Khronos官方维护，功能完整

### GLSL编译 (OpenGL)

- **状态**: ✅ 无需额外依赖
- **说明**: OpenGL使用运行时编译，GLSL源码直接传递给驱动
- **验证**: 基本验证（检查`#version`指令），完整验证需要OpenGL上下文

## 当前实现状态

### ✅ 已实现
- HLSL编译（使用D3DCompiler）
- GLSL源码处理（基本验证）
- Shader变体预处理（Keywords）
- ShaderLab解析（Properties, SubShader, Pass, Tags, LOD）

### ⚠️ 部分实现
- SPIR-V编译（需要shaderc/glslang库）
- Shader变体缓存和编译

### 📝 使用说明

#### HLSL编译
```cpp
ShaderCompiler::CompileOptions options;
options.targetBackend = Renderer::RenderBackend::DirectX12;
options.defines = {"ENABLE_LIGHTING", "USE_SHADOWS"};
options.optimize = true;

auto result = ShaderCompiler::Compile(hlslSource, Renderer::ShaderStage::Vertex, options);
if (result.success) {
    // 使用 result.hlslBytecode
}
```

#### GLSL编译
```cpp
ShaderCompiler::CompileOptions options;
options.targetBackend = Renderer::RenderBackend::OpenGL;
auto result = ShaderCompiler::CompileGLSL(glslSource, Renderer::ShaderStage::Fragment, options);
if (result.success) {
    // 使用 result.glslSource
}
```

#### SPIR-V编译（需要shaderc）
```cpp
ShaderCompiler::CompileOptions options;
options.targetBackend = Renderer::RenderBackend::Vulkan;
auto result = ShaderCompiler::CompileToSPIRV(glslSource, Renderer::ShaderStage::Vertex, options);
if (result.success) {
    // 使用 result.spirvBytecode
}
```

## 集成Shaderc步骤

1. **安装shaderc**:
   ```bash
   vcpkg install shaderc
   ```

2. **配置CMake**:
   在 `Engine/Asset/CMakeLists.txt` 中取消注释shaderc查找代码

3. **实现CompileWithShaderc**:
   在 `ShaderCompiler.cpp` 中取消注释并实现shaderc编译代码

4. **测试**:
   编译并测试SPIR-V编译功能

## 故障排除

### D3DCompiler未找到
- **问题**: `d3dcompiler.lib` 链接错误
- **解决**: 确保安装了Windows SDK和Visual Studio

### Shaderc未找到
- **问题**: SPIR-V编译失败
- **解决**: 
  1. 安装shaderc库
  2. 或使用glslangValidator命令行工具作为临时方案
  3. 或等待shaderc集成完成

### GLSL编译警告
- **问题**: "GLSL shader missing #version directive"
- **解决**: 在GLSL源码开头添加 `#version 430 core` 或类似版本指令
