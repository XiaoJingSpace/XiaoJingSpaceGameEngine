#include "VulkanRenderTarget.h"
#include "VulkanRenderAPI.h"
#include "VulkanTexture.h"
#include "VulkanUtils.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace Vulkan {

VulkanRenderTarget::VulkanRenderTarget(VulkanRenderAPI* api, const RenderTargetDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_framebuffer(VK_NULL_HANDLE)
    , m_renderPass(VK_NULL_HANDLE)
{
    // 创建颜色纹理
    for (uint32_t i = 0; i < m_desc.colorBufferCount; ++i) {
        TextureDesc colorDesc;
        colorDesc.type = TextureType::Texture2D;
        colorDesc.format = m_desc.colorFormat;
        colorDesc.width = m_desc.width;
        colorDesc.height = m_desc.height;
        colorDesc.mipLevels = 1;
        colorDesc.usage = TextureUsage::RenderTarget | TextureUsage::Sampled;
        
        m_colorTextures.push_back(std::make_unique<VulkanTexture>(m_api, colorDesc));
    }
    
    // 创建深度纹理
    if (m_desc.hasDepthStencil) {
        TextureDesc depthDesc;
        depthDesc.type = TextureType::Texture2D;
        depthDesc.format = m_desc.depthFormat;
        depthDesc.width = m_desc.width;
        depthDesc.height = m_desc.height;
        depthDesc.mipLevels = 1;
        depthDesc.usage = TextureUsage::DepthStencil | TextureUsage::Sampled;
        
        m_depthTexture = std::make_unique<VulkanTexture>(m_api, depthDesc);
    }
    
    CreateRenderPass();
    CreateFramebuffer();
}

VulkanRenderTarget::~VulkanRenderTarget() {
    DestroyResources();
}

void VulkanRenderTarget::CreateRenderPass() {
    std::vector<VkAttachmentDescription> attachments;
    
    // 颜色附件
    for (uint32_t i = 0; i < m_desc.colorBufferCount; ++i) {
        VkAttachmentDescription colorAttachment{};
        colorAttachment.format = ToVkFormat(m_desc.colorFormat);
        colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        colorAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        attachments.push_back(colorAttachment);
    }
    
    // 深度附件
    if (m_desc.hasDepthStencil) {
        VkAttachmentDescription depthAttachment{};
        depthAttachment.format = ToVkFormat(m_desc.depthFormat);
        depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        attachments.push_back(depthAttachment);
    }
    
    VkAttachmentReference colorAttachmentRef{};
    colorAttachmentRef.attachment = 0;
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    
    VkAttachmentReference depthAttachmentRef{};
    depthAttachmentRef.attachment = m_desc.colorBufferCount;
    depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = m_desc.colorBufferCount;
    subpass.pColorAttachments = &colorAttachmentRef;
    if (m_desc.hasDepthStencil) {
        subpass.pDepthStencilAttachment = &depthAttachmentRef;
    }
    
    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
    renderPassInfo.pAttachments = attachments.data();
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    
    if (vkCreateRenderPass(m_api->GetDevice(), &renderPassInfo, nullptr, &m_renderPass) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create render pass!");
    }
}

void VulkanRenderTarget::CreateFramebuffer() {
    std::vector<VkImageView> attachments;
    
    for (auto& colorTex : m_colorTextures) {
        attachments.push_back(colorTex->GetImageView());
    }
    
    if (m_depthTexture) {
        attachments.push_back(m_depthTexture->GetImageView());
    }
    
    VkFramebufferCreateInfo framebufferInfo{};
    framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebufferInfo.renderPass = m_renderPass;
    framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
    framebufferInfo.pAttachments = attachments.data();
    framebufferInfo.width = m_desc.width;
    framebufferInfo.height = m_desc.height;
    framebufferInfo.layers = 1;
    
    if (vkCreateFramebuffer(m_api->GetDevice(), &framebufferInfo, nullptr, &m_framebuffer) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create framebuffer!");
    }
}

void VulkanRenderTarget::DestroyResources() {
    VkDevice device = m_api->GetDevice();
    if (m_framebuffer != VK_NULL_HANDLE) {
        vkDestroyFramebuffer(device, m_framebuffer, nullptr);
        m_framebuffer = VK_NULL_HANDLE;
    }
    if (m_renderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device, m_renderPass, nullptr);
        m_renderPass = VK_NULL_HANDLE;
    }
    m_colorTextures.clear();
    m_depthTexture.reset();
}

ITexture* VulkanRenderTarget::GetColorTexture(uint32_t index) {
    if (index >= m_colorTextures.size()) return nullptr;
    return m_colorTextures[index].get();
}

ITexture* VulkanRenderTarget::GetDepthTexture() {
    return m_depthTexture.get();
}

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
