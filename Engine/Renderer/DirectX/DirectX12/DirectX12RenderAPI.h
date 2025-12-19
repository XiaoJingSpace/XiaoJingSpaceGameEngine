#pragma once

#include "../../RenderAPI.h"
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <memory>
#include <string>
#include <unordered_map>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX12 {

// Forward declarations
class DirectX12Texture;
class DirectX12Buffer;
class DirectX12Shader;
class DirectX12RenderTarget;
class DirectX12PipelineState;
class DirectX12DescriptorSet;
class DirectX12CommandBuffer;

/**
 * DirectX 12 渲染API实现
 */
class DirectX12RenderAPI : public IRenderAPI {
public:
    DirectX12RenderAPI();
    ~DirectX12RenderAPI() override;

    // IRenderAPI interface
    bool Initialize(RenderBackend backend, void* context) override;
    void Shutdown() override;
    RenderBackend GetBackend() const override { return RenderBackend::DirectX12; }
    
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

    // DirectX 12 specific
    ID3D12Device* GetDevice() const { return m_device.Get(); }
    ID3D12CommandQueue* GetCommandQueue() const { return m_commandQueue.Get(); }
    ID3D12CommandAllocator* GetCommandAllocator() const { return m_commandAllocator.Get(); }

private:
    bool m_initialized;
    void* m_context;
    
    ComPtr<ID3D12Device> m_device;
    ComPtr<ID3D12CommandQueue> m_commandQueue;
    ComPtr<ID3D12CommandAllocator> m_commandAllocator;
    ComPtr<IDXGISwapChain3> m_swapChain;
    UINT m_frameIndex;
    UINT m_frameCount;
    
    // 交换链
    struct SwapChainData {
        ComPtr<IDXGISwapChain3> swapChain;
        std::vector<ComPtr<ID3D12Resource>> renderTargets;
        std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> rtvHandles;
        std::unique_ptr<DirectX12RenderTarget> renderTargetWrapper;
        uint32_t width;
        uint32_t height;
        bool vsync;
    };
    std::unordered_map<void*, SwapChainData> m_swapChains;
    
    FrameStats m_frameStats;
    
    void CreateDevice();
    void CreateCommandQueue();
    void CreateCommandAllocator();
    void CreateSwapChainInternal(SwapChainData& swapChainData, void* windowHandle, uint32_t width, uint32_t height, bool vsync);
};

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
