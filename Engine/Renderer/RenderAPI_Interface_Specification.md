# RenderAPI.h 最终接口草案与后端实现边界

## 文档说明

本文档作为 **Rendering Agent** 的设计规范，定义了 `RenderAPI.h` 的最终接口草案，并详细说明各渲染后端（OpenGL / Vulkan / DirectX）的实现边界。

**设计原则**：
- ❌ 不实现 Editor UI
- ❌ 不操作 ECS / GameObject
- ❌ 不假设具体平台
- ✅ 接口可供 Runtime 和 Editor 复用
- ✅ 支持多后端渲染（OpenGL / Vulkan / DirectX）

---

## 一、接口设计概览

### 1.1 核心接口层次

```
IRenderAPI (主接口)
├── 资源创建接口
│   ├── ITexture (纹理)
│   ├── IBuffer (缓冲区)
│   ├── IShader (着色器)
│   ├── IRenderTarget (渲染目标)
│   ├── IPipelineState (管线状态)
│   └── IDescriptorSet (描述符集)
├── ICommandBuffer (命令缓冲区)
└── 交换链管理
```

### 1.2 接口设计原则

#### 1.2.1 平台无关性
- **窗口管理**：由 `PlatformAPI` 层提供窗口句柄，RenderAPI 仅接收 `void*` 句柄
- **上下文创建**：由 Platform 层创建渲染上下文（如 GLFW/EGL），RenderAPI 仅初始化
- **文件系统**：Shader 源码路径由调用者提供，RenderAPI 不直接访问文件系统

#### 1.2.2 游戏对象无关性
- **不依赖 ECS**：接口中不包含 Entity、Component 等概念
- **不依赖 GameObject**：接口中不包含 Transform、GameObject 等概念
- **纯渲染抽象**：仅提供底层 GPU 资源管理和命令录制能力

#### 1.2.3 Runtime/Editor 复用
- **Command Buffer 模式**：所有渲染命令通过 Command Buffer 录制，支持延迟执行
- **多线程支持**：Command Buffer 支持多线程录制，主线程提交
- **资源共享**：Runtime 和 Editor 可共享同一 RenderAPI 实例

---

## 二、核心接口定义

### 2.1 IRenderAPI 主接口

```cpp
class IRenderAPI {
public:
    // ========== 初始化与清理 ==========
    virtual bool Initialize(RenderBackend backend, void* context) = 0;
    virtual void Shutdown() = 0;
    virtual RenderBackend GetBackend() const = 0;
    
    // ========== 帧管理 ==========
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void WaitIdle() = 0;
    
    // ========== 资源创建 ==========
    virtual std::unique_ptr<ITexture> CreateTexture(const TextureDesc& desc) = 0;
    virtual std::unique_ptr<IBuffer> CreateBuffer(const BufferDesc& desc) = 0;
    virtual std::unique_ptr<IShader> CreateShader(const ShaderDesc& desc) = 0;
    virtual std::unique_ptr<IRenderTarget> CreateRenderTarget(const RenderTargetDesc& desc) = 0;
    virtual std::unique_ptr<IPipelineState> CreatePipelineState(...) = 0;
    virtual std::unique_ptr<IDescriptorSet> CreateDescriptorSet() = 0;
    virtual void* CreateSampler(const SamplerDesc& desc) = 0;
    virtual void DestroySampler(void* sampler) = 0;
    
    // ========== 命令缓冲区 ==========
    virtual std::unique_ptr<ICommandBuffer> CreateCommandBuffer(bool primary = true) = 0;
    virtual void SubmitCommandBuffer(ICommandBuffer* cmdBuf, void* waitSemaphore = nullptr, void* signalSemaphore = nullptr) = 0;
    
    // ========== 交换链 ==========
    virtual void* CreateSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync = true) = 0;
    virtual void DestroySwapChain(void* swapChain) = 0;
    virtual IRenderTarget* GetSwapChainRenderTarget(void* swapChain) = 0;
    virtual void PresentSwapChain(void* swapChain) = 0;
    virtual void ResizeSwapChain(void* swapChain, uint32_t width, uint32_t height) = 0;
    
    // ========== 查询与统计 ==========
    virtual std::string GetGPUName() const = 0;
    virtual std::string GetDriverVersion() const = 0;
    virtual uint32_t GetMaxTextureSize() const = 0;
    virtual uint32_t GetMaxUniformBufferSize() const = 0;
    virtual FrameStats GetFrameStats() const = 0;
};
```

### 2.2 ICommandBuffer 接口

```cpp
class ICommandBuffer {
public:
    // ========== 生命周期 ==========
    virtual void Begin() = 0;
    virtual void End() = 0;
    virtual void Reset() = 0;
    
    // ========== 渲染目标设置 ==========
    virtual void SetRenderTarget(IRenderTarget* target) = 0;
    virtual void SetRenderTargets(uint32_t count, IRenderTarget** targets) = 0;
    virtual void ClearRenderTarget(IRenderTarget* target, ClearFlags flags, const ClearValue& value) = 0;
    
    // ========== 视口和裁剪 ==========
    virtual void SetViewport(const Viewport& viewport) = 0;
    virtual void SetViewports(uint32_t count, const Viewport* viewports) = 0;
    virtual void SetScissorRect(const ScissorRect& rect) = 0;
    virtual void SetScissorRects(uint32_t count, const ScissorRect* rects) = 0;
    
    // ========== 管线状态 ==========
    virtual void SetPipelineState(IPipelineState* pipeline) = 0;
    virtual void SetBlendState(const BlendState& state) = 0;
    virtual void SetDepthStencilState(const DepthStencilState& state) = 0;
    virtual void SetRasterizerState(const RasterizerState& state) = 0;
    
    // ========== 资源绑定 ==========
    virtual void SetDescriptorSet(uint32_t index, IDescriptorSet* descriptorSet) = 0;
    virtual void SetVertexBuffer(uint32_t slot, IBuffer* buffer, size_t offset = 0) = 0;
    virtual void SetVertexBuffers(uint32_t startSlot, uint32_t count, IBuffer** buffers, const size_t* offsets = nullptr) = 0;
    virtual void SetIndexBuffer(IBuffer* buffer, size_t offset = 0, bool is32Bit = false) = 0;
    
    // ========== 绘制命令 ==========
    virtual void Draw(uint32_t vertexCount, uint32_t instanceCount = 1, uint32_t firstVertex = 0, uint32_t firstInstance = 0) = 0;
    virtual void DrawIndexed(uint32_t indexCount, uint32_t instanceCount = 1, uint32_t firstIndex = 0, int32_t vertexOffset = 0, uint32_t firstInstance = 0) = 0;
    virtual void DrawIndirect(IBuffer* buffer, size_t offset, uint32_t drawCount = 1) = 0;
    
    // ========== 计算着色器 ==========
    virtual void Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) = 0;
    virtual void DispatchIndirect(IBuffer* buffer, size_t offset) = 0;
    
    // ========== 资源传输 ==========
    virtual void CopyBuffer(IBuffer* src, IBuffer* dst, size_t srcOffset, size_t dstOffset, size_t size) = 0;
    virtual void CopyTexture(ITexture* src, ITexture* dst, const uint32_t* srcOffset, const uint32_t* dstOffset, const uint32_t* extent) = 0;
    virtual void CopyBufferToTexture(IBuffer* src, ITexture* dst, size_t bufferOffset, uint32_t mipLevel = 0) = 0;
    virtual void CopyTextureToBuffer(ITexture* src, IBuffer* dst, size_t bufferOffset, uint32_t mipLevel = 0) = 0;
    
    // ========== 同步 ==========
    virtual void Barrier() = 0;  // 内存屏障（Vulkan需要，OpenGL/DX11可能为空操作）
};
```

### 2.3 资源接口

#### ITexture
- `GetDesc()` - 获取纹理描述
- `GetNativeHandle()` - 获取原生句柄（用于 ImGui 等第三方库）
- `UpdateData()` - 更新纹理数据
- `UpdateSubData()` - 更新子区域数据
- `GenerateMipmaps()` - 生成 Mipmap

#### IBuffer
- `GetDesc()` - 获取缓冲区描述
- `GetSize()` - 获取大小
- `GetNativeHandle()` - 获取原生句柄
- `UpdateData()` - 更新数据
- `Map()` / `Unmap()` - CPU 内存映射

#### IShader
- `GetDesc()` - 获取 Shader 描述
- `GetStage()` - 获取 Shader 阶段
- `GetNativeHandle()` - 获取原生句柄
- `IsValid()` - 检查是否有效

#### IRenderTarget
- `GetDesc()` - 获取渲染目标描述
- `GetWidth()` / `GetHeight()` - 获取尺寸
- `GetColorTexture()` - 获取颜色纹理
- `GetDepthTexture()` - 获取深度纹理
- `GetNativeHandle()` - 获取原生句柄

#### IPipelineState
- `IsValid()` - 检查是否有效
- `GetNativeHandle()` - 获取原生句柄

#### IDescriptorSet
- `SetUniformBuffer()` - 设置 Uniform Buffer
- `SetStorageBuffer()` - 设置 Storage Buffer
- `SetTexture()` - 设置纹理
- `SetStorageTexture()` - 设置 Storage Texture
- `Update()` - 提交更新
- `GetNativeHandle()` - 获取原生句柄

---

## 三、各后端实现边界

### 3.1 OpenGL 后端

#### 3.1.1 核心特性
- **版本要求**：OpenGL 4.3+（支持 Compute Shader 和 SSBO）
- **上下文管理**：由 Platform 层提供 GLFW/EGL 上下文
- **扩展支持**：使用 GLEW 或 GLAD 加载扩展

#### 3.1.2 实现边界

**资源管理**
- 使用 `glGenTextures()` / `glDeleteTextures()` 管理纹理
- 使用 `glGenBuffers()` / `glDeleteBuffers()` 管理缓冲区
- 纹理格式转换：将 `TextureFormat` 映射到 GL 内部格式（`GL_RGBA8`, `GL_RGBA32F` 等）
- Mipmap 生成：使用 `glGenerateMipmap()`

**Command Buffer 实现**
- OpenGL 是**立即模式**，Command Buffer 需要**模拟**
- **录制阶段**：记录命令到内存（`std::vector<Command>`），不立即执行
- **提交阶段**：按顺序执行所有命令
- **优化**：合并相同状态的连续命令，减少状态切换

**状态管理**
- OpenGL 是**全局状态机**，需要跟踪状态变化
- 维护状态缓存（绑定的纹理、缓冲区、Program 等）
- 避免冗余状态切换（如已绑定的纹理不再绑定）

**Pipeline State**
- OpenGL 使用**分离的 Shader 和状态**
- `CreatePipelineState()`：编译并链接 Shader（`glLinkProgram()`）
- `SetPipelineState()`：绑定 Program，应用渲染状态（`glUseProgram()` + 状态设置）

**Uniform Buffer**
- 使用 UBO（Uniform Buffer Object）
- `SetUniformBuffer()`：调用 `glBindBufferBase(GL_UNIFORM_BUFFER, binding, buffer)`

**交换链**
- OpenGL 使用默认 Framebuffer（0）
- `CreateSwapChain()`：GLFW 已创建上下文，返回占位符
- `GetSwapChainRenderTarget()`：返回包装默认 Framebuffer 的 RenderTarget
- `PresentSwapChain()`：调用 `glfwSwapBuffers()`

**限制与约束**
- **多线程**：OpenGL 上下文绑定线程，Command Buffer 录制需在主线程
- **同步**：使用 `glFinish()` 或 `glFenceSync()` 实现 `WaitIdle()`
- **扩展**：某些功能需检查扩展（如 `GL_ARB_compute_shader`）

---

### 3.2 Vulkan 后端

#### 3.2.1 核心特性
- **版本要求**：Vulkan 1.0+
- **显式管理**：所有资源、命令、同步都需显式管理
- **多线程友好**：原生支持多线程 Command Buffer 录制

#### 3.2.2 实现边界

**初始化**
```cpp
bool VulkanRenderAPI::Initialize(RenderBackend backend, void* context) {
    // 1. 创建 Instance
    VkInstanceCreateInfo instanceInfo = {...};
    vkCreateInstance(&instanceInfo, nullptr, &m_Instance);
    
    // 2. 选择物理设备
    vkEnumeratePhysicalDevices(m_Instance, &deviceCount, devices);
    
    // 3. 创建逻辑设备
    VkDeviceCreateInfo deviceInfo = {...};
    vkCreateDevice(m_PhysicalDevice, &deviceInfo, nullptr, &m_Device);
    
    // 4. 创建命令池
    VkCommandPoolCreateInfo poolInfo = {...};
    vkCreateCommandPool(m_Device, &poolInfo, nullptr, &m_CommandPool);
    
    return true;
}
```

**资源管理**
- **内存分配**：使用 `vkAllocateMemory()`，需查询内存类型
- **布局转换**：使用 `VkImageMemoryBarrier` 转换图像布局
- **同步**：使用 `VkSemaphore` / `VkFence` 同步

**Command Buffer 实现**
- Vulkan 的 Command Buffer 是**原生支持**的
- **Primary/Secondary**：区分主命令缓冲区和辅助命令缓冲区
- **一次性录制**：Command Buffer 录制后不可修改（除非重置）
- **多线程**：每个线程使用独立的 Command Pool

**Pipeline State**
- Vulkan 使用**Pipeline 对象**（预编译状态）
- **预编译**：所有状态在创建时编译，运行时仅绑定
- **Pipeline Cache**：使用 `VkPipelineCache` 加速创建
- **动态状态**：部分状态可设为动态（如 Viewport）

**Descriptor Set**
- **布局**：使用 `VkDescriptorSetLayout` 定义绑定布局
- **更新**：使用 `vkUpdateDescriptorSets()` 更新绑定
- **池化**：使用 `VkDescriptorPool` 管理 Descriptor Set 生命周期

**同步**
```cpp
void VulkanRenderAPI::SubmitCommandBuffer(
    ICommandBuffer* cmdBuf,
    void* waitSemaphore,
    void* signalSemaphore
) {
    VkSubmitInfo submitInfo = {};
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmdBuf->GetHandle();
    
    if (waitSemaphore) {
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &reinterpret_cast<VkSemaphore>(waitSemaphore);
    }
    
    vkQueueSubmit(m_GraphicsQueue, 1, &submitInfo, fence);
}
```

**交换链**
- **图像获取**：使用 `vkAcquireNextImageKHR()` 获取可用图像
- **Present**：使用 `vkQueuePresentKHR()` 呈现
- **同步**：使用 Semaphore 同步图像获取和呈现

**限制与约束**
- **显式同步**：所有资源访问需显式同步（Barrier/Semaphore）
- **内存管理**：需手动管理设备内存分配
- **验证层**：开发时启用 `VK_LAYER_KHRONOS_validation` 调试

---

### 3.3 DirectX 11 后端

#### 3.3.1 核心特性
- **版本要求**：DirectX 11.0+
- **设备上下文**：使用 `ID3D11Device` 和 `ID3D11DeviceContext`
- **Windows 平台**：仅支持 Windows

#### 3.3.2 实现边界

**初始化**
```cpp
bool DirectX11RenderAPI::Initialize(RenderBackend backend, void* context) {
    DXGI_SWAP_CHAIN_DESC swapChainDesc = {...};
    D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        flags,
        featureLevels,
        ARRAYSIZE(featureLevels),
        D3D11_SDK_VERSION,
        &swapChainDesc,
        &m_SwapChain,
        &m_Device,
        &m_FeatureLevel,
        &m_Context
    );
    return true;
}
```

**资源管理**
- **资源视图**：使用 `ID3D11ShaderResourceView` / `ID3D11RenderTargetView`
- **格式转换**：将 `TextureFormat` 映射到 `DXGI_FORMAT`
- **Mipmap**：使用 `D3DX11GenerateMipmaps()` 或手动生成

**Command Buffer 实现**
- DirectX 11 是**立即模式**，类似 OpenGL
- **推荐策略**：使用 **Deferred Context** 支持多线程
```cpp
void DirectX11RenderAPI::CreateCommandBuffer(bool primary) {
    ID3D11DeviceContext* context;
    if (primary) {
        context = m_ImmediateContext;  // 主线程
    } else {
        m_Device->CreateDeferredContext(0, &context);  // 工作线程
    }
    return std::make_unique<DirectX11CommandBuffer>(context);
}
```

**Pipeline State**
- DirectX 11 使用**分离的对象**
- **Shader 编译**：使用 `D3DCompile()` 编译 HLSL
- **状态对象**：使用 `CreateBlendState()` / `CreateDepthStencilState()` 创建状态
- **绑定**：使用 `OMSetBlendState()` / `OMSetDepthStencilState()` 绑定

**Constant Buffer**
- Uniform Buffer 在 DX11 中称为 Constant Buffer
- 使用 `Map()` / `Unmap()` 更新数据

**交换链**
- 在 `Initialize()` 时已创建 SwapChain
- `GetSwapChainRenderTarget()`：从 SwapChain 获取后备缓冲区，创建 RTV

**限制与约束**
- **平台限制**：仅 Windows 平台
- **多线程**：需使用 Deferred Context 支持多线程录制
- **同步**：使用 `ID3D11Query` 或 `ID3D11Fence` 实现同步

---

### 3.4 DirectX 12 后端（可选）

#### 3.4.1 核心特性
- **版本要求**：DirectX 12.0+
- **显式管理**：类似 Vulkan，需显式管理资源、命令、同步
- **多线程友好**：原生支持多线程 Command Buffer 录制

#### 3.4.2 实现边界

**初始化**
```cpp
bool DirectX12RenderAPI::Initialize(RenderBackend backend, void* context) {
    D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_Device));
    
    D3D12_COMMAND_QUEUE_DESC queueDesc = {...};
    m_Device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_CommandQueue));
    
    m_Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_CommandAllocator));
    
    return true;
}
```

**Command Buffer**
- 使用 `ID3D12GraphicsCommandList`
- `Begin()`：重置 Command Allocator 和 Command List
- `End()`：关闭 Command List（`Close()`）

**Pipeline State**
- 使用 `ID3D12PipelineState` 和 `ID3D12RootSignature`
- 创建时预编译所有状态

**资源管理**
- **描述符堆**：使用 `ID3D12DescriptorHeap` 管理描述符
- **资源屏障**：使用 `D3D12_RESOURCE_BARRIER` 转换资源状态
- **同步**：使用 `ID3D12Fence` 同步

**限制与约束**
- **复杂度高**：实现复杂度接近 Vulkan
- **平台限制**：仅 Windows 10+
- **内存管理**：需手动管理上传堆、默认堆

---

## 四、各后端对比总结

| 特性 | OpenGL | Vulkan | DirectX 11 | DirectX 12 |
|------|--------|--------|------------|------------|
| **复杂度** | 低 | 高 | 中 | 高 |
| **性能** | 中 | 高 | 中 | 高 |
| **多线程** | 受限 | 优秀 | 受限 | 优秀 |
| **平台支持** | 跨平台 | 跨平台 | Windows | Windows |
| **Command Buffer** | 模拟 | 原生 | 模拟/Deferred | 原生 |
| **状态管理** | 全局状态机 | 显式对象 | 分离对象 | 显式对象 |
| **内存管理** | 自动 | 手动 | 自动 | 手动 |
| **同步** | 简单 | 显式 | 简单 | 显式 |

---

## 五、实现建议

### 5.1 开发优先级

1. **OpenGL**：最简单，适合快速原型和跨平台
2. **DirectX 11**：Windows 平台，中等复杂度
3. **Vulkan**：高性能需求，跨平台
4. **DirectX 12**：Windows 高性能，可选

### 5.2 代码组织

```cpp
// 每个后端独立命名空间
namespace Engine {
namespace Renderer {
namespace OpenGL {
    class OpenGLRenderAPI : public IRenderAPI { ... };
}
namespace Vulkan {
    class VulkanRenderAPI : public IRenderAPI { ... };
}
namespace DirectX11 {
    class DirectX11RenderAPI : public IRenderAPI { ... };
}
}
}
```

### 5.3 工厂函数实现

```cpp
std::unique_ptr<IRenderAPI> CreateRenderAPI(RenderBackend backend) {
    switch (backend) {
        case RenderBackend::OpenGL:
            return std::make_unique<OpenGL::OpenGLRenderAPI>();
        case RenderBackend::Vulkan:
            return std::make_unique<Vulkan::VulkanRenderAPI>();
        case RenderBackend::DirectX11:
            return std::make_unique<DirectX11::DirectX11RenderAPI>();
        case RenderBackend::DirectX12:
            return std::make_unique<DirectX12::DirectX12RenderAPI>();
        default:
            return nullptr;
    }
}
```

---

## 六、接口使用示例

### 6.1 基本渲染流程

```cpp
// 1. 初始化
auto renderAPI = CreateRenderAPI(RenderBackend::OpenGL);
renderAPI->Initialize(RenderBackend::OpenGL, platformContext);

// 2. 创建资源
auto texture = renderAPI->CreateTexture(textureDesc);
auto buffer = renderAPI->CreateBuffer(bufferDesc);
auto shader = renderAPI->CreateShader(shaderDesc);
auto pipeline = renderAPI->CreatePipelineState(vertexShader, fragmentShader, blendState, depthState, rasterState);

// 3. 创建 Command Buffer
auto cmdBuf = renderAPI->CreateCommandBuffer(true);

// 4. 录制命令
cmdBuf->Begin();
cmdBuf->SetRenderTarget(renderTarget);
cmdBuf->SetPipelineState(pipeline.get());
cmdBuf->SetVertexBuffer(0, buffer.get());
cmdBuf->DrawIndexed(indexCount);
cmdBuf->End();

// 5. 提交执行
renderAPI->SubmitCommandBuffer(cmdBuf.get());

// 6. Present
renderAPI->PresentSwapChain(swapChain);
```

### 6.2 多线程录制示例

```cpp
// 主线程
auto primaryCmdBuf = renderAPI->CreateCommandBuffer(true);

// 工作线程
auto secondaryCmdBuf = renderAPI->CreateCommandBuffer(false);
secondaryCmdBuf->Begin();
secondaryCmdBuf->SetPipelineState(pipeline.get());
secondaryCmdBuf->DrawIndexed(indexCount);
secondaryCmdBuf->End();

// 主线程提交
renderAPI->SubmitCommandBuffer(primaryCmdBuf.get());
renderAPI->SubmitCommandBuffer(secondaryCmdBuf.get());
```

---

## 七、常见问题

### Q1: OpenGL 如何实现多线程 Command Buffer？

**A**: OpenGL 上下文绑定线程，但可以通过以下方式模拟：
- 主线程：创建 Command Buffer 并录制命令
- 工作线程：准备数据（CPU 端），不直接调用 GL
- 提交时：在主线程执行所有命令

### Q2: Vulkan 的 Pipeline State 创建很慢怎么办？

**A**: 使用 `VkPipelineCache` 缓存已编译的 Pipeline，避免重复编译。

### Q3: DirectX 11 的 Deferred Context 性能如何？

**A**: 在较新驱动上性能良好，但需注意：
- 避免频繁创建/销毁 Deferred Context
- 合理分配工作负载
- 某些操作必须在 Immediate Context 执行（如 Present）

### Q4: 如何统一各后端的 Shader 格式？

**A**: 推荐方案：
- **方案1**：使用 GLSL，运行时转换为各后端格式
- **方案2**：使用中间格式（SPIR-V），各后端编译
- **方案3**：提供多格式 Shader 文件，按后端选择

### Q5: 资源格式转换如何处理？

**A**: 在 `CreateTexture()` 等接口中，将统一的 `TextureFormat` 映射到后端特定格式：
```cpp
// OpenGL
GLenum ToGLFormat(TextureFormat format) { ... }

// Vulkan
VkFormat ToVkFormat(TextureFormat format) { ... }

// DirectX
DXGI_FORMAT ToDXGIFormat(TextureFormat format) { ... }
```

---

## 八、总结

### 8.1 接口设计要点

1. **平台无关**：不依赖具体平台 API，通过 `void*` 句柄传递平台资源
2. **游戏对象无关**：不包含 ECS/GameObject 概念，纯渲染抽象
3. **Runtime/Editor 复用**：通过 Command Buffer 模式支持延迟执行
4. **多线程友好**：Command Buffer 支持多线程录制

### 8.2 后端实现要点

1. **完全实现接口**：不遗漏任何方法
2. **错误处理**：优雅处理错误，不崩溃
3. **性能优化**：避免不必要的状态切换和资源创建
4. **线程安全**：正确处理多线程场景
5. **资源管理**：正确管理资源生命周期，避免泄漏

### 8.3 实现优先级

建议优先实现 **OpenGL** 后端，验证接口设计的合理性，再逐步实现其他后端。

---

**文档版本**：1.0  
**最后更新**：2024  
**维护者**：Rendering Agent
