#include "OpenGLRenderAPI.h"
#include "OpenGLUtils.h"
#include <iostream>

namespace Engine {
namespace Renderer {
namespace OpenGL {

OpenGLRenderAPI::OpenGLRenderAPI()
    : m_initialized(false)
    , m_context(nullptr)
{
    m_frameStats = {};
}

OpenGLRenderAPI::~OpenGLRenderAPI() {
    Shutdown();
}

bool OpenGLRenderAPI::Initialize(RenderBackend backend, void* context) {
    if (m_initialized) {
        return true;
    }
    
    if (backend != RenderBackend::OpenGL) {
        std::cerr << "OpenGLRenderAPI: Invalid backend type" << std::endl;
        return false;
    }
    
    m_context = context;
    
#ifdef GLAD_AVAILABLE
    // GLAD initialization should be done by the platform layer (e.g., GLFW)
    // Just verify OpenGL context is available
    if (!gladLoadGL()) {
        std::cerr << "OpenGLRenderAPI: Failed to load OpenGL functions" << std::endl;
        return false;
    }
    
    std::cout << "OpenGLRenderAPI: GLAD initialized successfully" << std::endl;
    std::cout << "OpenGLRenderAPI: OpenGL " << GLAD_VERSION_MAJOR << "." << GLAD_VERSION_MINOR << std::endl;
    std::cout << "OpenGLRenderAPI: OpenGL " << reinterpret_cast<const char*>(glGetString(GL_VERSION)) << std::endl;
    std::cout << "OpenGLRenderAPI: GPU " << reinterpret_cast<const char*>(glGetString(GL_RENDERER)) << std::endl;
#elif defined(GLEW_AVAILABLE)
    // Initialize GLEW
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "OpenGLRenderAPI: Failed to initialize GLEW: " << glewGetErrorString(err) << std::endl;
        return false;
    }
    
    // Check for OpenGL 3.3+ support
    if (!GLEW_VERSION_3_3) {
        std::cerr << "OpenGLRenderAPI: OpenGL 3.3 or higher is required" << std::endl;
        return false;
    }
    
    std::cout << "OpenGLRenderAPI: GLEW initialized successfully" << std::endl;
    std::cout << "OpenGLRenderAPI: OpenGL " << reinterpret_cast<const char*>(glGetString(GL_VERSION)) << std::endl;
    std::cout << "OpenGLRenderAPI: GPU " << reinterpret_cast<const char*>(glGetString(GL_RENDERER)) << std::endl;
#else
    // Fallback: Check OpenGL version without GLEW
    const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    if (!version) {
        std::cerr << "OpenGLRenderAPI: Failed to get OpenGL version" << std::endl;
        return false;
    }
    
    std::cout << "OpenGLRenderAPI: Initialized with OpenGL " << version << std::endl;
    std::cout << "OpenGLRenderAPI: Warning - GLEW not available, using system OpenGL headers" << std::endl;
#endif
    
    m_initialized = true;
    return true;
}

void OpenGLRenderAPI::Shutdown() {
    m_swapChains.clear();
    m_initialized = false;
    m_context = nullptr;
}

void OpenGLRenderAPI::BeginFrame() {
    m_frameStats = {}; // 重置统计信息
}

void OpenGLRenderAPI::EndFrame() {
    // OpenGL 不需要特殊处理
}

void OpenGLRenderAPI::WaitIdle() {
    glFinish();
}

std::unique_ptr<ITexture> OpenGLRenderAPI::CreateTexture(const TextureDesc& desc) {
    return std::make_unique<OpenGLTexture>(desc);
}

std::unique_ptr<IBuffer> OpenGLRenderAPI::CreateBuffer(const BufferDesc& desc) {
    return std::make_unique<OpenGLBuffer>(desc);
}

std::unique_ptr<IShader> OpenGLRenderAPI::CreateShader(const ShaderDesc& desc) {
    return std::make_unique<OpenGLShader>(desc);
}

std::unique_ptr<IRenderTarget> OpenGLRenderAPI::CreateRenderTarget(const RenderTargetDesc& desc) {
    return std::make_unique<OpenGLRenderTarget>(desc);
}

std::unique_ptr<IPipelineState> OpenGLRenderAPI::CreatePipelineState(
    IShader* vertexShader,
    IShader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
{
    auto* glVertexShader = dynamic_cast<OpenGLShader*>(vertexShader);
    auto* glFragmentShader = dynamic_cast<OpenGLShader*>(fragmentShader);
    
    return std::make_unique<OpenGLPipelineState>(
        glVertexShader,
        glFragmentShader,
        blendState,
        depthStencilState,
        rasterizerState
    );
}

std::unique_ptr<IDescriptorSet> OpenGLRenderAPI::CreateDescriptorSet() {
    return std::make_unique<OpenGLDescriptorSet>();
}

void* OpenGLRenderAPI::CreateSampler(const SamplerDesc& desc) {
    // OpenGL 使用纹理参数，不需要单独的采样器对象
    // 返回描述符的指针作为句柄
    return new SamplerDesc(desc);
}

void OpenGLRenderAPI::DestroySampler(void* sampler) {
    if (sampler) {
        delete reinterpret_cast<SamplerDesc*>(sampler);
    }
}

std::unique_ptr<ICommandBuffer> OpenGLRenderAPI::CreateCommandBuffer(bool primary) {
    return std::make_unique<OpenGLCommandBuffer>();
}

void OpenGLRenderAPI::SubmitCommandBuffer(ICommandBuffer* commandBuffer, void* waitSemaphore, void* signalSemaphore) {
    if (!commandBuffer) return;
    
    auto* glCmdBuffer = dynamic_cast<OpenGLCommandBuffer*>(commandBuffer);
    if (glCmdBuffer) {
        glCmdBuffer->Execute();
    }
}

void* OpenGLRenderAPI::CreateSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync) {
    SwapChain swapChain;
    swapChain.windowHandle = windowHandle;
    swapChain.width = width;
    swapChain.height = height;
    swapChain.vsync = vsync;
    
    CreateDefaultRenderTarget(swapChain);
    
    void* handle = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(windowHandle));
    m_swapChains[handle] = std::move(swapChain);
    
    return handle;
}

void OpenGLRenderAPI::DestroySwapChain(void* swapChain) {
    m_swapChains.erase(swapChain);
}

IRenderTarget* OpenGLRenderAPI::GetSwapChainRenderTarget(void* swapChain) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end()) {
        return it->second.defaultRenderTarget.get();
    }
    return nullptr;
}

void OpenGLRenderAPI::PresentSwapChain(void* swapChain) {
    // OpenGL 的 Present 由平台层处理（glfwSwapBuffers）
    // 这里不需要特殊处理
}

void OpenGLRenderAPI::ResizeSwapChain(void* swapChain, uint32_t width, uint32_t height) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end()) {
        it->second.width = width;
        it->second.height = height;
        CreateDefaultRenderTarget(it->second);
    }
}

void OpenGLRenderAPI::CreateDefaultRenderTarget(SwapChain& swapChain) {
    // OpenGL 使用默认 Framebuffer (0)
    // 创建一个包装默认 Framebuffer 的 RenderTarget
    RenderTargetDesc desc;
    desc.width = swapChain.width;
    desc.height = swapChain.height;
    desc.colorFormat = TextureFormat::RGBA8_UNORM;
    desc.depthFormat = TextureFormat::D24_UNORM_S8_UINT;
    desc.colorBufferCount = 1;
    desc.hasDepthStencil = true;
    
    // 注意：这里实际上不需要创建真正的 RenderTarget
    // 因为 OpenGL 使用默认 Framebuffer
    // 但为了接口一致性，我们创建一个占位符
    swapChain.defaultRenderTarget = std::make_unique<OpenGLRenderTarget>(desc);
}

std::string OpenGLRenderAPI::GetGPUName() const {
    const char* vendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    if (vendor && renderer) {
        return std::string(vendor) + " " + std::string(renderer);
    }
    return "Unknown GPU";
}

std::string OpenGLRenderAPI::GetDriverVersion() const {
    const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    if (version) {
        return std::string(version);
    }
    return "Unknown Version";
}

uint32_t OpenGLRenderAPI::GetMaxTextureSize() const {
    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    return static_cast<uint32_t>(maxSize);
}

uint32_t OpenGLRenderAPI::GetMaxUniformBufferSize() const {
    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_UNIFORM_BUFFER_SIZE, &maxSize);
    return static_cast<uint32_t>(maxSize);
}

IRenderAPI::FrameStats OpenGLRenderAPI::GetFrameStats() const {
    return m_frameStats;
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
