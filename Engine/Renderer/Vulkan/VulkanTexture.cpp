#include "VulkanTexture.h"
#include "VulkanRenderAPI.h"
#include "VulkanUtils.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace Vulkan {

VulkanTexture::VulkanTexture(VulkanRenderAPI* api, const TextureDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_image(VK_NULL_HANDLE)
    , m_imageView(VK_NULL_HANDLE)
    , m_memory(VK_NULL_HANDLE)
    , m_layout(VK_IMAGE_LAYOUT_UNDEFINED)
{
    CreateImage();
    CreateImageView();
}

VulkanTexture::~VulkanTexture() {
    DestroyResources();
}

void VulkanTexture::CreateImage() {
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = ToVkImageType(m_desc.type);
    imageInfo.extent.width = m_desc.width;
    imageInfo.extent.height = m_desc.height;
    imageInfo.extent.depth = m_desc.depth;
    imageInfo.mipLevels = m_desc.mipLevels;
    imageInfo.arrayLayers = m_desc.arrayLayers;
    imageInfo.format = ToVkFormat(m_desc.format);
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = ToVkImageUsage(m_desc.usage);
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    
    if (m_desc.type == TextureType::TextureCube) {
        imageInfo.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    }
    
    VkDevice device = m_api->GetDevice();
    if (vkCreateImage(device, &imageInfo, nullptr, &m_image) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create image!");
    }
    
    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(device, m_image, &memRequirements);
    
    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = FindMemoryType(
        m_api->GetPhysicalDevice(),
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );
    
    if (vkAllocateMemory(device, &allocInfo, nullptr, &m_memory) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate image memory!");
    }
    
    vkBindImageMemory(device, m_image, m_memory, 0);
}

void VulkanTexture::CreateImageView() {
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = m_image;
    viewInfo.viewType = (m_desc.type == TextureType::TextureCube) ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = ToVkFormat(m_desc.format);
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = m_desc.mipLevels;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = m_desc.arrayLayers;
    
    if (vkCreateImageView(m_api->GetDevice(), &viewInfo, nullptr, &m_imageView) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create texture image view!");
    }
}

void VulkanTexture::DestroyResources() {
    VkDevice device = m_api->GetDevice();
    if (m_imageView != VK_NULL_HANDLE) {
        vkDestroyImageView(device, m_imageView, nullptr);
        m_imageView = VK_NULL_HANDLE;
    }
    if (m_image != VK_NULL_HANDLE) {
        vkDestroyImage(device, m_image, nullptr);
        m_image = VK_NULL_HANDLE;
    }
    if (m_memory != VK_NULL_HANDLE) {
        vkFreeMemory(device, m_memory, nullptr);
        m_memory = VK_NULL_HANDLE;
    }
}

bool VulkanTexture::UpdateData(const void* data, uint32_t mipLevel, uint32_t arrayLayer) {
    // Vulkan 需要先上传到暂存缓冲区，然后复制到图像
    // 这里简化处理，实际需要完整的传输流程
    return false; // TODO: 实现完整的数据更新
}

bool VulkanTexture::UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                                  uint32_t width, uint32_t height, uint32_t depth,
                                  uint32_t mipLevel, uint32_t arrayLayer) {
    return false; // TODO: 实现完整的数据更新
}

bool VulkanTexture::GenerateMipmaps() {
    // Vulkan 需要命令缓冲区来生成 mipmap
    return false; // TODO: 实现 mipmap 生成
}

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
