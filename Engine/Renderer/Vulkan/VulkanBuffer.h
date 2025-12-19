#pragma once

#include "../RenderAPI.h"
#include <vulkan/vulkan.h>

namespace Engine {
namespace Renderer {
namespace Vulkan {

class VulkanRenderAPI;

/**
 * Vulkan 缓冲区实现
 */
class VulkanBuffer : public IBuffer {
public:
    VulkanBuffer(VulkanRenderAPI* api, const BufferDesc& desc);
    ~VulkanBuffer() override;

    // IBuffer interface
    const BufferDesc& GetDesc() const override { return m_desc; }
    size_t GetSize() const override { return m_desc.size; }
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(m_buffer); }
    
    bool UpdateData(const void* data, size_t offset = 0, size_t size = 0) override;
    
    void* Map(BufferUsage usage) override;
    void Unmap() override;

    // Vulkan specific
    VkBuffer GetBuffer() const { return m_buffer; }
    VkDeviceMemory GetMemory() const { return m_memory; }

private:
    VulkanRenderAPI* m_api;
    BufferDesc m_desc;
    VkBuffer m_buffer;
    VkDeviceMemory m_memory;
    void* m_mapped;
    
    void CreateBuffer();
    void DestroyResources();
};

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
