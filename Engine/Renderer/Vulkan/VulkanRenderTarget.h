#pragma once

#include "../RenderAPI.h"
#include <vulkan/vulkan.h>
#include <vector>
#include <memory>

namespace Engine {
namespace Renderer {
namespace Vulkan {

class VulkanRenderAPI;
class VulkanTexture;

/**
 * Vulkan 渲染目标实现
 */
class VulkanRenderTarget : public IRenderTarget {
public:
    VulkanRenderTarget(VulkanRenderAPI* api, const RenderTargetDesc& desc);
    ~VulkanRenderTarget() override;

    // IRenderTarget interface
    const RenderTargetDesc& GetDesc() const override { return m_desc; }
    uint32_t GetWidth() const override { return m_desc.width; }
    uint32_t GetHeight() const override { return m_desc.height; }
    
    ITexture* GetColorTexture(uint32_t index = 0) override;
    ITexture* GetDepthTexture() override;
    
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(m_framebuffer); }

    // Vulkan specific
    VkFramebuffer GetFramebuffer() const { return m_framebuffer; }
    VkRenderPass GetRenderPass() const { return m_renderPass; }

private:
    VulkanRenderAPI* m_api;
    RenderTargetDesc m_desc;
    VkFramebuffer m_framebuffer;
    VkRenderPass m_renderPass;
    std::vector<std::unique_ptr<VulkanTexture>> m_colorTextures;
    std::unique_ptr<VulkanTexture> m_depthTexture;
    
    void CreateRenderPass();
    void CreateFramebuffer();
    void DestroyResources();
};

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
