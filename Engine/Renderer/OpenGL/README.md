# OpenGL 渲染器实现

## 概述

这是 OpenGL 后端的完整实现，遵循 `RenderAPI.h` 接口规范。

## 文件结构

```
OpenGL/
├── OpenGLUtils.h/cpp          # 工具函数（格式转换、错误检查）
├── OpenGLTexture.h/cpp        # 纹理资源实现
├── OpenGLBuffer.h/cpp         # 缓冲区资源实现
├── OpenGLShader.h/cpp         # Shader 资源实现
├── OpenGLRenderTarget.h/cpp   # 渲染目标实现
├── OpenGLPipelineState.h/cpp  # 管线状态实现
├── OpenGLDescriptorSet.h/cpp  # 描述符集实现
├── OpenGLCommandBuffer.h/cpp  # 命令缓冲区实现（模拟）
└── OpenGLRenderAPI.h/cpp       # 主接口实现
```

## 实现特点

### 1. 命令缓冲区模拟
- OpenGL 是立即模式，Command Buffer 通过记录命令到内存来模拟
- 提交时按顺序执行所有命令
- 支持多线程录制（但需在主线程执行）

### 2. 资源管理
- 使用 `std::unique_ptr` 管理资源生命周期
- 资源在析构时自动清理
- 支持纹理、缓冲区、Shader、渲染目标等所有资源类型

### 3. 状态管理
- Pipeline State 包含 Shader 程序和渲染状态
- 应用状态时避免冗余切换
- 支持混合、深度模板、光栅化等所有状态

### 4. 格式转换
- 统一的 `TextureFormat` 映射到 OpenGL 格式
- 支持常见格式（RGBA8, RGBA32F, D24S8 等）
- 支持压缩格式（BC1-BC7）

## 使用示例

```cpp
// 1. 创建渲染API
auto renderAPI = CreateRenderAPI(RenderBackend::OpenGL);
renderAPI->Initialize(RenderBackend::OpenGL, platformContext);

// 2. 创建资源
TextureDesc textureDesc;
textureDesc.width = 512;
textureDesc.height = 512;
textureDesc.format = TextureFormat::RGBA8_UNORM;
auto texture = renderAPI->CreateTexture(textureDesc);

BufferDesc bufferDesc;
bufferDesc.type = BufferType::Vertex;
bufferDesc.size = 1024;
bufferDesc.usage = BufferUsage::Static;
auto buffer = renderAPI->CreateBuffer(bufferDesc);

// 3. 创建 Shader
ShaderDesc vertexShaderDesc;
vertexShaderDesc.stage = ShaderStage::Vertex;
vertexShaderDesc.source = "#version 430 core\n...";
auto vertexShader = renderAPI->CreateShader(vertexShaderDesc);

ShaderDesc fragmentShaderDesc;
fragmentShaderDesc.stage = ShaderStage::Fragment;
fragmentShaderDesc.source = "#version 430 core\n...";
auto fragmentShader = renderAPI->CreateShader(fragmentShaderDesc);

// 4. 创建 Pipeline State
BlendState blendState;
DepthStencilState depthState;
RasterizerState rasterState;
auto pipeline = renderAPI->CreatePipelineState(
    vertexShader.get(), fragmentShader.get(),
    blendState, depthState, rasterState
);

// 5. 创建 Command Buffer
auto cmdBuf = renderAPI->CreateCommandBuffer(true);

// 6. 录制命令
cmdBuf->Begin();
cmdBuf->SetRenderTarget(renderTarget);
cmdBuf->SetPipelineState(pipeline.get());
cmdBuf->SetVertexBuffer(0, buffer.get());
cmdBuf->DrawIndexed(indexCount);
cmdBuf->End();

// 7. 提交执行
renderAPI->SubmitCommandBuffer(cmdBuf.get());
```

## 注意事项

### 1. OpenGL 上下文
- OpenGL 上下文必须由 Platform 层创建（GLFW/EGL）
- 上下文必须绑定到当前线程
- Command Buffer 执行必须在主线程

### 2. 版本要求
- 需要 OpenGL 4.3+（支持 Compute Shader 和 SSBO）
- 某些功能需要扩展支持（如压缩纹理）

### 3. 线程安全
- 资源创建必须在主线程
- Command Buffer 录制可以在多线程，但执行必须在主线程
- 建议使用单线程渲染

### 4. 错误处理
- 使用 `GL_CHECK_ERROR()` 宏检查错误
- 错误会输出到 stderr
- 资源创建失败返回 `nullptr`

## 待完善功能

1. **完整的命令执行**：部分命令（如 CopyTexture）需要完善
2. **间接绘制**：DrawIndirect 需要实现
3. **计算着色器**：Dispatch 命令需要完善
4. **采样器对象**：OpenGL 使用纹理参数，但可以创建独立的采样器对象
5. **性能优化**：命令合并、状态缓存等

## 依赖

- OpenGL 4.3+
- GLFW/EGL（由 Platform 层提供）
- C++17 标准库

## 测试建议

1. **单元测试**：每个资源类的创建和销毁
2. **集成测试**：完整的渲染流程（Clear -> Draw -> Present）
3. **性能测试**：命令缓冲区执行性能
4. **兼容性测试**：不同 GPU 驱动版本
