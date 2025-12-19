#pragma once

#include "../RenderAPI.h"
#include <vulkan/vulkan.h>
#include <memory>

namespace Engine {
namespace Renderer {
namespace Vulkan {

class VulkanRenderAPI;
class VulkanShader;

/**
 * Vulkan 管线状态实现
 */
class VulkanPipelineState : public IPipelineState {
public:
    VulkanPipelineState(
        VulkanRenderAPI* api,
        VulkanShader* vertexShader,
        VulkanShader* fragmentShader,
        const BlendState& blendState,
        const DepthStencilState& depthStencilState,
        const RasterizerState& rasterizerState
    );
    ~VulkanPipelineState() override;

    // IPipelineState interface
    bool IsValid() const override { return m_pipeline != VK_NULL_HANDLE; }
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(m_pipeline); }

    // Vulkan specific
    VkPipeline GetPipeline() const { return m_pipeline; }
    VkPipelineLayout GetLayout() const { return m_layout; }

private:
    VulkanRenderAPI* m_api;
    VkPipeline m_pipeline;
    VkPipelineLayout m_layout;
    
    BlendState m_blendState;
    DepthStencilState m_depthStencilState;
    RasterizerState m_rasterizerState;
    
    void CreatePipelineLayout();
    void CreateGraphicsPipeline(
        VulkanShader* vertexShader,
        VulkanShader* fragmentShader
    );
    void DestroyResources();
};

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
