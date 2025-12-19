#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include <string>

namespace Engine {
namespace Renderer {

// ============================================================================
// Forward Declarations
// ============================================================================

class ICommandBuffer;
class ITexture;
class IBuffer;
class IShader;
class IRenderTarget;
class IPipelineState;
class IDescriptorSet;

// ============================================================================
// Enums and Types
// ============================================================================

/**
 * 渲染后端类型
 */
enum class RenderBackend {
    OpenGL,
    Vulkan,
    DirectX11,
    DirectX12
};

/**
 * 纹理格式
 */
enum class TextureFormat {
    // 8-bit formats
    R8_UNORM,
    R8_SNORM,
    R8_UINT,
    R8_SINT,
    
    // 16-bit formats
    RG8_UNORM,
    RG8_SNORM,
    RG16_UNORM,
    RG16_SNORM,
    RG16_FLOAT,
    
    // 32-bit formats
    RGB8_UNORM,
    RGB8_SRGB,
    RGBA8_UNORM,
    RGBA8_SRGB,
    RGBA16_FLOAT,
    RG32_FLOAT,
    RGBA32_FLOAT,
    
    // Depth formats
    D16_UNORM,
    D24_UNORM_S8_UINT,
    D32_FLOAT,
    D32_FLOAT_S8_UINT,
    
    // Compressed formats
    BC1_UNORM,
    BC1_SRGB,
    BC2_UNORM,
    BC2_SRGB,
    BC3_UNORM,
    BC3_SRGB,
    BC4_UNORM,
    BC5_UNORM,
    BC7_UNORM,
    BC7_SRGB
};

/**
 * 纹理类型
 */
enum class TextureType {
    Texture2D,
    Texture3D,
    TextureCube,
    Texture2DArray
};

/**
 * 纹理使用标志
 */
enum class TextureUsage : uint32_t {
    None = 0,
    Sampled = 1 << 0,        // 采样（只读）
    Storage = 1 << 1,        // 存储（读写）
    RenderTarget = 1 << 2,   // 渲染目标
    DepthStencil = 1 << 3,   // 深度模板
    TransferSrc = 1 << 4,    // 传输源
    TransferDst = 1 << 5     // 传输目标
};

inline TextureUsage operator|(TextureUsage a, TextureUsage b) {
    return static_cast<TextureUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

inline TextureUsage operator&(TextureUsage a, TextureUsage b) {
    return static_cast<TextureUsage>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}

/**
 * 缓冲区类型
 */
enum class BufferType {
    Vertex,
    Index,
    Uniform,
    Storage,
    Indirect
};

/**
 * 缓冲区使用标志
 */
enum class BufferUsage : uint32_t {
    None = 0,
    Static = 1 << 0,      // 静态数据（很少更新）
    Dynamic = 1 << 1,     // 动态数据（频繁更新）
    Stream = 1 << 2,      // 流式数据（每帧更新）
    Mapped = 1 << 3       // 可映射到CPU内存
};

inline BufferUsage operator|(BufferUsage a, BufferUsage b) {
    return static_cast<BufferUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

/**
 * Shader 阶段
 */
enum class ShaderStage {
    Vertex,
    Fragment,
    Geometry,
    Compute,
    TessellationControl,
    TessellationEvaluation
};

/**
 * 图元类型
 */
enum class PrimitiveType {
    Points,
    Lines,
    LineStrip,
    Triangles,
    TriangleStrip,
    TriangleFan
};

/**
 * 混合因子
 */
enum class BlendFactor {
    Zero,
    One,
    SrcColor,
    OneMinusSrcColor,
    DstColor,
    OneMinusDstColor,
    SrcAlpha,
    OneMinusSrcAlpha,
    DstAlpha,
    OneMinusDstAlpha
};

/**
 * 混合操作
 */
enum class BlendOp {
    Add,
    Subtract,
    ReverseSubtract,
    Min,
    Max
};

/**
 * 深度比较函数
 */
enum class CompareOp {
    Never,
    Less,
    Equal,
    LessOrEqual,
    Greater,
    NotEqual,
    GreaterOrEqual,
    Always
};

/**
 * 面剔除模式
 */
enum class CullMode {
    None,
    Front,
    Back,
    FrontAndBack
};

/**
 * 多边形填充模式
 */
enum class PolygonMode {
    Fill,
    Line,
    Point
};

/**
 * 纹理过滤模式
 */
enum class FilterMode {
    Nearest,
    Linear
};

/**
 * 纹理环绕模式
 */
enum class WrapMode {
    Repeat,
    ClampToEdge,
    ClampToBorder,
    MirroredRepeat
};

/**
 * 清除标志
 */
enum class ClearFlags : uint32_t {
    None = 0,
    Color = 1 << 0,
    Depth = 1 << 1,
    Stencil = 1 << 2
};

inline ClearFlags operator|(ClearFlags a, ClearFlags b) {
    return static_cast<ClearFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

/**
 * 视口描述
 */
struct Viewport {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float minDepth = 0.0f;
    float maxDepth = 1.0f;
};

/**
 * 裁剪矩形
 */
struct ScissorRect {
    int32_t x = 0;
    int32_t y = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};

/**
 * 清除值
 */
struct ClearValue {
    float color[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    float depth = 1.0f;
    uint32_t stencil = 0;
};

/**
 * 纹理描述
 */
struct TextureDesc {
    TextureType type = TextureType::Texture2D;
    TextureFormat format = TextureFormat::RGBA8_UNORM;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t depth = 1;
    uint32_t mipLevels = 1;
    uint32_t arrayLayers = 1;
    TextureUsage usage = TextureUsage::Sampled;
    bool generateMips = false;
};

/**
 * 缓冲区描述
 */
struct BufferDesc {
    BufferType type = BufferType::Vertex;
    size_t size = 0;
    BufferUsage usage = BufferUsage::Static;
    const void* initialData = nullptr;
};

/**
 * Shader 描述
 */
struct ShaderDesc {
    ShaderStage stage = ShaderStage::Vertex;
    std::string source;           // Shader 源码或字节码路径
    std::string entryPoint = "main";
    std::vector<std::string> defines;  // 预处理器定义
};

/**
 * 渲染目标描述
 */
struct RenderTargetDesc {
    uint32_t width = 0;
    uint32_t height = 0;
    TextureFormat colorFormat = TextureFormat::RGBA8_UNORM;
    TextureFormat depthFormat = TextureFormat::D24_UNORM_S8_UINT;
    uint32_t colorBufferCount = 1;
    bool hasDepthStencil = true;
};

/**
 * 混合状态
 */
struct BlendState {
    bool enable = false;
    BlendFactor srcColor = BlendFactor::One;
    BlendFactor dstColor = BlendFactor::Zero;
    BlendOp colorOp = BlendOp::Add;
    BlendFactor srcAlpha = BlendFactor::One;
    BlendFactor dstAlpha = BlendFactor::Zero;
    BlendOp alphaOp = BlendOp::Add;
    bool writeR = true;
    bool writeG = true;
    bool writeB = true;
    bool writeA = true;
};

/**
 * 深度模板状态
 */
struct DepthStencilState {
    bool depthTest = true;
    bool depthWrite = true;
    CompareOp depthCompare = CompareOp::Less;
    bool stencilTest = false;
    uint8_t stencilReadMask = 0xFF;
    uint8_t stencilWriteMask = 0xFF;
    CompareOp stencilFrontCompare = CompareOp::Always;
    uint32_t stencilFrontFail = 0;
    uint32_t stencilFrontDepthFail = 0;
    uint32_t stencilFrontPass = 0;
    CompareOp stencilBackCompare = CompareOp::Always;
    uint32_t stencilBackFail = 0;
    uint32_t stencilBackDepthFail = 0;
    uint32_t stencilBackPass = 0;
};

/**
 * 光栅化状态
 */
struct RasterizerState {
    CullMode cullMode = CullMode::Back;
    PolygonMode polygonMode = PolygonMode::Fill;
    bool frontFaceCCW = true;
    bool depthClip = true;
    bool scissorTest = false;
    float lineWidth = 1.0f;
};

/**
 * 采样器描述
 */
struct SamplerDesc {
    FilterMode minFilter = FilterMode::Linear;
    FilterMode magFilter = FilterMode::Linear;
    FilterMode mipFilter = FilterMode::Linear;
    WrapMode wrapU = WrapMode::Repeat;
    WrapMode wrapV = WrapMode::Repeat;
    WrapMode wrapW = WrapMode::Repeat;
    float minLod = 0.0f;
    float maxLod = 1000.0f;
    float lodBias = 0.0f;
    CompareOp compareOp = CompareOp::Never;
    bool anisotropy = false;
    float maxAnisotropy = 1.0f;
    float borderColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
};

// ============================================================================
// GPU Resource Interfaces
// ============================================================================

/**
 * 纹理接口
 */
class ITexture {
public:
    virtual ~ITexture() = default;
    
    virtual const TextureDesc& GetDesc() const = 0;
    virtual void* GetNativeHandle() const = 0;  // 返回后端原生句柄（用于ImGui等）
    
    // 更新纹理数据
    virtual bool UpdateData(const void* data, uint32_t mipLevel = 0, uint32_t arrayLayer = 0) = 0;
    virtual bool UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                               uint32_t width, uint32_t height, uint32_t depth,
                               uint32_t mipLevel = 0, uint32_t arrayLayer = 0) = 0;
    
    // 生成 Mipmap
    virtual bool GenerateMipmaps() = 0;
};

/**
 * 缓冲区接口
 */
class IBuffer {
public:
    virtual ~IBuffer() = default;
    
    virtual const BufferDesc& GetDesc() const = 0;
    virtual size_t GetSize() const = 0;
    virtual void* GetNativeHandle() const = 0;
    
    // 更新缓冲区数据
    virtual bool UpdateData(const void* data, size_t offset = 0, size_t size = 0) = 0;
    
    // 映射到CPU内存（用于频繁更新的缓冲区）
    virtual void* Map(BufferUsage usage) = 0;
    virtual void Unmap() = 0;
};

/**
 * Shader 接口
 */
class IShader {
public:
    virtual ~IShader() = default;
    
    virtual const ShaderDesc& GetDesc() const = 0;
    virtual ShaderStage GetStage() const = 0;
    virtual void* GetNativeHandle() const = 0;
    
    // 反射信息（Uniform/Attribute布局）
    virtual bool IsValid() const = 0;
};

/**
 * 渲染目标接口
 */
class IRenderTarget {
public:
    virtual ~IRenderTarget() = default;
    
    virtual const RenderTargetDesc& GetDesc() const = 0;
    virtual uint32_t GetWidth() const = 0;
    virtual uint32_t GetHeight() const = 0;
    
    // 获取颜色和深度纹理
    virtual ITexture* GetColorTexture(uint32_t index = 0) = 0;
    virtual ITexture* GetDepthTexture() = 0;
    
    virtual void* GetNativeHandle() const = 0;
};

/**
 * 管线状态接口（Shader + 渲染状态）
 */
class IPipelineState {
public:
    virtual ~IPipelineState() = 0;
    
    virtual bool IsValid() const = 0;
    virtual void* GetNativeHandle() const = 0;
};

inline IPipelineState::~IPipelineState() = default;

/**
 * 描述符集接口（Uniform/Texture绑定）
 */
class IDescriptorSet {
public:
    virtual ~IDescriptorSet() = default;
    
    virtual void SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) = 0;
    virtual void SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) = 0;
    virtual void SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler = nullptr) = 0;
    virtual void SetStorageTexture(uint32_t binding, ITexture* texture) = 0;
    
    virtual bool Update() = 0;  // 提交更新
    virtual void* GetNativeHandle() const = 0;
};

// ============================================================================
// Command Buffer Interface
// ============================================================================

/**
 * 命令缓冲区接口
 * 
 * 用于记录渲染命令，支持多线程录制，主线程提交执行
 */
class ICommandBuffer {
public:
    virtual ~ICommandBuffer() = default;
    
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

// ============================================================================
// Render API Interface
// ============================================================================

/**
 * 渲染API接口
 * 
 * 这是渲染系统的核心抽象，所有后端必须实现此接口
 * 接口设计遵循以下原则：
 * 1. 不依赖具体平台（窗口、输入等由Platform层提供）
 * 2. 不依赖ECS/GameObject（仅提供底层渲染能力）
 * 3. Runtime和Editor可复用（通过Command Buffer模式）
 */
class IRenderAPI {
public:
    virtual ~IRenderAPI() = default;
    
    // ========== 初始化与清理 ==========
    
    /**
     * 初始化渲染API
     * @param backend 后端类型
     * @param context 平台提供的渲染上下文（窗口句柄等）
     * @return 是否成功
     */
    virtual bool Initialize(RenderBackend backend, void* context) = 0;
    
    /**
     * 清理资源
     */
    virtual void Shutdown() = 0;
    
    /**
     * 获取当前后端类型
     */
    virtual RenderBackend GetBackend() const = 0;
    
    // ========== 帧管理 ==========
    
    /**
     * 开始新帧
     */
    virtual void BeginFrame() = 0;
    
    /**
     * 结束当前帧并提交
     */
    virtual void EndFrame() = 0;
    
    /**
     * 等待GPU完成所有命令（用于同步）
     */
    virtual void WaitIdle() = 0;
    
    // ========== 资源创建 ==========
    
    /**
     * 创建纹理
     */
    virtual std::unique_ptr<ITexture> CreateTexture(const TextureDesc& desc) = 0;
    
    /**
     * 创建缓冲区
     */
    virtual std::unique_ptr<IBuffer> CreateBuffer(const BufferDesc& desc) = 0;
    
    /**
     * 创建Shader
     */
    virtual std::unique_ptr<IShader> CreateShader(const ShaderDesc& desc) = 0;
    
    /**
     * 创建渲染目标
     */
    virtual std::unique_ptr<IRenderTarget> CreateRenderTarget(const RenderTargetDesc& desc) = 0;
    
    /**
     * 创建管线状态
     * @param vertexShader 顶点着色器
     * @param fragmentShader 片段着色器（可为null，用于计算管线）
     * @param blendState 混合状态
     * @param depthStencilState 深度模板状态
     * @param rasterizerState 光栅化状态
     */
    virtual std::unique_ptr<IPipelineState> CreatePipelineState(
        IShader* vertexShader,
        IShader* fragmentShader,
        const BlendState& blendState,
        const DepthStencilState& depthStencilState,
        const RasterizerState& rasterizerState
    ) = 0;
    
    /**
     * 创建描述符集
     */
    virtual std::unique_ptr<IDescriptorSet> CreateDescriptorSet() = 0;
    
    /**
     * 创建采样器
     * @return 返回采样器句柄（后端特定）
     */
    virtual void* CreateSampler(const SamplerDesc& desc) = 0;
    virtual void DestroySampler(void* sampler) = 0;
    
    // ========== 命令缓冲区 ==========
    
    /**
     * 创建命令缓冲区
     * @param primary 是否为主命令缓冲区（Vulkan需要区分）
     */
    virtual std::unique_ptr<ICommandBuffer> CreateCommandBuffer(bool primary = true) = 0;
    
    /**
     * 提交命令缓冲区到GPU
     * @param commandBuffer 命令缓冲区
     * @param waitSemaphore 等待的信号量（Vulkan，可为null）
     * @param signalSemaphore 触发的信号量（Vulkan，可为null）
     */
    virtual void SubmitCommandBuffer(ICommandBuffer* commandBuffer, void* waitSemaphore = nullptr, void* signalSemaphore = nullptr) = 0;
    
    // ========== 交换链 ==========
    
    /**
     * 创建交换链（用于窗口渲染）
     * @param windowHandle 窗口句柄
     * @param width 宽度
     * @param height 高度
     * @param vsync 垂直同步
     */
    virtual void* CreateSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync = true) = 0;
    
    /**
     * 销毁交换链
     */
    virtual void DestroySwapChain(void* swapChain) = 0;
    
    /**
     * 获取交换链的后备缓冲区（作为渲染目标）
     */
    virtual IRenderTarget* GetSwapChainRenderTarget(void* swapChain) = 0;
    
    /**
     * 交换链呈现（Present）
     */
    virtual void PresentSwapChain(void* swapChain) = 0;
    
    /**
     * 调整交换链大小
     */
    virtual void ResizeSwapChain(void* swapChain, uint32_t width, uint32_t height) = 0;
    
    // ========== 查询与统计 ==========
    
    /**
     * 获取GPU信息
     */
    virtual std::string GetGPUName() const = 0;
    virtual std::string GetDriverVersion() const = 0;
    virtual uint32_t GetMaxTextureSize() const = 0;
    virtual uint32_t GetMaxUniformBufferSize() const = 0;
    
    /**
     * 获取当前帧统计信息
     */
    struct FrameStats {
        uint32_t drawCalls = 0;
        uint32_t triangles = 0;
        uint32_t vertices = 0;
    };
    virtual FrameStats GetFrameStats() const = 0;
};

// ============================================================================
// Factory Function
// ============================================================================

/**
 * 创建渲染API实例
 * @param backend 后端类型
 * @return 渲染API实例
 */
std::unique_ptr<IRenderAPI> CreateRenderAPI(RenderBackend backend);

} // namespace Renderer
} // namespace Engine
