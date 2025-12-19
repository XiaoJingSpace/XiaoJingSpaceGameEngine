#include "VulkanBuffer.h"
#include "VulkanRenderAPI.h"
#include "VulkanUtils.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace Vulkan {

VulkanBuffer::VulkanBuffer(VulkanRenderAPI* api, const BufferDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_buffer(VK_NULL_HANDLE)
    , m_memory(VK_NULL_HANDLE)
    , m_mapped(nullptr)
{
    CreateBuffer();
}

VulkanBuffer::~VulkanBuffer() {
    DestroyResources();
}

void VulkanBuffer::CreateBuffer() {
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = m_desc.size;
    bufferInfo.usage = ToVkBufferUsage(m_desc.type, m_desc.usage);
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    
    VkDevice device = m_api->GetDevice();
    if (vkCreateBuffer(device, &bufferInfo, nullptr, &m_buffer) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create buffer!");
    }
    
    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(device, m_buffer, &memRequirements);
    
    VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    if (m_desc.usage & BufferUsage::Mapped) {
        properties |= VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    } else {
        properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    }
    
    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = FindMemoryType(
        m_api->GetPhysicalDevice(),
        memRequirements.memoryTypeBits,
        properties
    );
    
    if (vkAllocateMemory(device, &allocInfo, nullptr, &m_memory) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate buffer memory!");
    }
    
    vkBindBufferMemory(device, m_buffer, m_memory, 0);
    
    if (m_desc.initialData) {
        UpdateData(m_desc.initialData, 0, m_desc.size);
    }
}

void VulkanBuffer::DestroyResources() {
    if (m_mapped) {
        Unmap();
    }
    
    VkDevice device = m_api->GetDevice();
    if (m_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(device, m_buffer, nullptr);
        m_buffer = VK_NULL_HANDLE;
    }
    if (m_memory != VK_NULL_HANDLE) {
        vkFreeMemory(device, m_memory, nullptr);
        m_memory = VK_NULL_HANDLE;
    }
}

bool VulkanBuffer::UpdateData(const void* data, size_t offset, size_t size) {
    if (!data) return false;
    
    size_t updateSize = (size == 0) ? m_desc.size - offset : size;
    if (offset + updateSize > m_desc.size) return false;
    
    void* mapped;
    if (vkMapMemory(m_api->GetDevice(), m_memory, offset, updateSize, 0, &mapped) != VK_SUCCESS) {
        return false;
    }
    
    memcpy(mapped, data, updateSize);
    vkUnmapMemory(m_api->GetDevice(), m_memory);
    
    return true;
}

void* VulkanBuffer::Map(BufferUsage usage) {
    if (m_mapped) return m_mapped;
    
    if (vkMapMemory(m_api->GetDevice(), m_memory, 0, m_desc.size, 0, &m_mapped) != VK_SUCCESS) {
        return nullptr;
    }
    
    return m_mapped;
}

void VulkanBuffer::Unmap() {
    if (m_mapped) {
        vkUnmapMemory(m_api->GetDevice(), m_memory);
        m_mapped = nullptr;
    }
}

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
