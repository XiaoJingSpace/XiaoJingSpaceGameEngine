#pragma once

#include "../RenderAPI.h"
#include "OpenGLTexture.h"
#include "OpenGLBuffer.h"
#include "OpenGLShader.h"
#include "OpenGLRenderTarget.h"
#include "OpenGLPipelineState.h"
#include "OpenGLDescriptorSet.h"
#include "OpenGLCommandBuffer.h"
#include <unordered_map>
#include <memory>
#include <string>

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL 渲染API实现
 */
class OpenGLRenderAPI : public IRenderAPI {
public:
    OpenGLRenderAPI();
    ~OpenGLRenderAPI() override;

    // IRenderAPI interface
    bool Initialize(RenderBackend backend, void* context) override;
    void Shutdown() override;
    RenderBackend GetBackend() const override { return RenderBackend::OpenGL; }
    
    void BeginFrame() override;
    void EndFrame() override;
    void WaitIdle() override;
    
    std::unique_ptr<ITexture> CreateTexture(const TextureDesc& desc) override;
    std::unique_ptr<IBuffer> CreateBuffer(const BufferDesc& desc) override;
    std::unique_ptr<IShader> CreateShader(const ShaderDesc& desc) override;
    std::unique_ptr<IRenderTarget> CreateRenderTarget(const RenderTargetDesc& desc) override;
    std::unique_ptr<IPipelineState> CreatePipelineState(
        IShader* vertexShader,
        IShader* fragmentShader,
        const BlendState& blendState,
        const DepthStencilState& depthStencilState,
        const RasterizerState& rasterizerState
    ) override;
    std::unique_ptr<IDescriptorSet> CreateDescriptorSet() override;
    void* CreateSampler(const SamplerDesc& desc) override;
    void DestroySampler(void* sampler) override;
    
    std::unique_ptr<ICommandBuffer> CreateCommandBuffer(bool primary = true) override;
    void SubmitCommandBuffer(ICommandBuffer* commandBuffer, void* waitSemaphore = nullptr, void* signalSemaphore = nullptr) override;
    
    void* CreateSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync = true) override;
    void DestroySwapChain(void* swapChain) override;
    IRenderTarget* GetSwapChainRenderTarget(void* swapChain) override;
    void PresentSwapChain(void* swapChain) override;
    void ResizeSwapChain(void* swapChain, uint32_t width, uint32_t height) override;
    
    std::string GetGPUName() const override;
    std::string GetDriverVersion() const override;
    uint32_t GetMaxTextureSize() const override;
    uint32_t GetMaxUniformBufferSize() const override;
    FrameStats GetFrameStats() const override;

private:
    bool m_initialized;
    void* m_context;
    
    // 交换链
    struct SwapChain {
        void* windowHandle;
        uint32_t width;
        uint32_t height;
        bool vsync;
        std::unique_ptr<OpenGLRenderTarget> defaultRenderTarget;
    };
    std::unordered_map<void*, SwapChain> m_swapChains;
    
    // 统计信息
    FrameStats m_frameStats;
    
    // 默认渲染目标（用于交换链）
    void CreateDefaultRenderTarget(SwapChain& swapChain);
};

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
