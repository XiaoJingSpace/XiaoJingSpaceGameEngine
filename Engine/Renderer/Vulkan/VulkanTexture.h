#pragma once

#include "../RenderAPI.h"
#include <vulkan/vulkan.h>

namespace Engine {
namespace Renderer {
namespace Vulkan {

class VulkanRenderAPI;

/**
 * Vulkan 纹理实现
 */
class VulkanTexture : public ITexture {
public:
    VulkanTexture(VulkanRenderAPI* api, const TextureDesc& desc);
    ~VulkanTexture() override;

    // ITexture interface
    const TextureDesc& GetDesc() const override { return m_desc; }
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(m_image); }
    
    bool UpdateData(const void* data, uint32_t mipLevel = 0, uint32_t arrayLayer = 0) override;
    bool UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                       uint32_t width, uint32_t height, uint32_t depth,
                       uint32_t mipLevel = 0, uint32_t arrayLayer = 0) override;
    
    bool GenerateMipmaps() override;

    // Vulkan specific
    VkImage GetImage() const { return m_image; }
    VkImageView GetImageView() const { return m_imageView; }
    VkImageLayout GetLayout() const { return m_layout; }
    void SetLayout(VkImageLayout layout) { m_layout = layout; }

private:
    VulkanRenderAPI* m_api;
    TextureDesc m_desc;
    VkImage m_image;
    VkImageView m_imageView;
    VkDeviceMemory m_memory;
    VkImageLayout m_layout;
    
    void CreateImage();
    void CreateImageView();
    void DestroyResources();
};

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
