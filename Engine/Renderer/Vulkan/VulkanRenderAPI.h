#pragma once

#include "../RenderAPI.h"
#include <vulkan/vulkan.h>
#include <vector>
#include <memory>
#include <string>
#include <unordered_map>

namespace Engine {
namespace Renderer {
namespace Vulkan {

// Forward declarations
class VulkanTexture;
class VulkanBuffer;
class VulkanShader;
class VulkanRenderTarget;
class VulkanPipelineState;
class VulkanDescriptorSet;
class VulkanCommandBuffer;

/**
 * Vulkan 渲染API实现
 */
class VulkanRenderAPI : public IRenderAPI {
public:
    VulkanRenderAPI();
    ~VulkanRenderAPI() override;

    // IRenderAPI interface
    bool Initialize(RenderBackend backend, void* context) override;
    void Shutdown() override;
    RenderBackend GetBackend() const override { return RenderBackend::Vulkan; }
    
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

    // Vulkan specific
    VkInstance GetInstance() const { return m_instance; }
    VkDevice GetDevice() const { return m_device; }
    VkPhysicalDevice GetPhysicalDevice() const { return m_physicalDevice; }
    VkQueue GetGraphicsQueue() const { return m_graphicsQueue; }
    VkCommandPool GetCommandPool() const { return m_commandPool; }

private:
    bool m_initialized;
    void* m_context;
    
    VkInstance m_instance;
    VkPhysicalDevice m_physicalDevice;
    VkDevice m_device;
    VkQueue m_graphicsQueue;
    VkCommandPool m_commandPool;
    uint32_t m_graphicsQueueFamily;
    
    // 交换链
    struct SwapChain {
        VkSwapchainKHR swapchain;
        std::vector<VkImage> images;
        std::vector<VkImageView> imageViews;
        std::vector<std::unique_ptr<VulkanRenderTarget>> renderTargets;
        uint32_t width;
        uint32_t height;
        bool vsync;
    };
    std::unordered_map<void*, SwapChain> m_swapChains;
    
    FrameStats m_frameStats;
    
    void CreateInstance();
    void SelectPhysicalDevice();
    void CreateLogicalDevice();
    void CreateCommandPool();
    void CreateSwapChainInternal(SwapChain& swapChain, void* windowHandle, uint32_t width, uint32_t height, bool vsync);
};

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
