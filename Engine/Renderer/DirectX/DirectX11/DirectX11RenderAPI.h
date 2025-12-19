#pragma once

#include "../../RenderAPI.h"
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <memory>
#include <string>
#include <unordered_map>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX11 {

// Forward declarations
class DirectX11Texture;
class DirectX11Buffer;
class DirectX11Shader;
class DirectX11RenderTarget;
class DirectX11PipelineState;
class DirectX11DescriptorSet;
class DirectX11CommandBuffer;

/**
 * DirectX 11 渲染API实现
 */
class DirectX11RenderAPI : public IRenderAPI {
public:
    DirectX11RenderAPI();
    ~DirectX11RenderAPI() override;

    // IRenderAPI interface
    bool Initialize(RenderBackend backend, void* context) override;
    void Shutdown() override;
    RenderBackend GetBackend() const override { return RenderBackend::DirectX11; }
    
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

    // DirectX 11 specific
    ID3D11Device* GetDevice() const { return m_device.Get(); }
    ID3D11DeviceContext* GetImmediateContext() const { return m_immediateContext.Get(); }

private:
    bool m_initialized;
    void* m_context;
    
    ComPtr<ID3D11Device> m_device;
    ComPtr<ID3D11DeviceContext> m_immediateContext;
    ComPtr<IDXGISwapChain> m_swapChain;
    D3D_FEATURE_LEVEL m_featureLevel;
    
    // 交换链
    struct SwapChainData {
        ComPtr<IDXGISwapChain> swapChain;
        std::unique_ptr<DirectX11RenderTarget> renderTarget;
        uint32_t width;
        uint32_t height;
        bool vsync;
    };
    std::unordered_map<void*, SwapChainData> m_swapChains;
    
    FrameStats m_frameStats;
    
    void CreateDeviceAndSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync);
};

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
