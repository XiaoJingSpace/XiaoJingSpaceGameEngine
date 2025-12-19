#include "VulkanDescriptorSet.h"
#include "VulkanRenderAPI.h"
#include "VulkanUtils.h"
#include "VulkanBuffer.h"
#include "VulkanTexture.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace Vulkan {

VulkanDescriptorSet::VulkanDescriptorSet(VulkanRenderAPI* api)
    : m_api(api)
    , m_descriptorSet(VK_NULL_HANDLE)
    , m_layout(VK_NULL_HANDLE)
{
    CreateDescriptorSetLayout();
    AllocateDescriptorSet();
}

VulkanDescriptorSet::~VulkanDescriptorSet() {
    DestroyResources();
}

void VulkanDescriptorSet::CreateDescriptorSetLayout() {
    std::vector<VkDescriptorSetLayoutBinding> bindings;
    
    // 收集所有绑定
    for (const auto& [binding, _] : m_uniformBuffers) {
        VkDescriptorSetLayoutBinding layoutBinding{};
        layoutBinding.binding = binding;
        layoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        layoutBinding.descriptorCount = 1;
        layoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        bindings.push_back(layoutBinding);
    }
    
    for (const auto& [binding, _] : m_storageBuffers) {
        VkDescriptorSetLayoutBinding layoutBinding{};
        layoutBinding.binding = binding;
        layoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        layoutBinding.descriptorCount = 1;
        layoutBinding.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        bindings.push_back(layoutBinding);
    }
    
    for (const auto& [binding, _] : m_textures) {
        VkDescriptorSetLayoutBinding layoutBinding{};
        layoutBinding.binding = binding;
        layoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        layoutBinding.descriptorCount = 1;
        layoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        bindings.push_back(layoutBinding);
    }
    
    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
    layoutInfo.pBindings = bindings.data();
    
    if (vkCreateDescriptorSetLayout(m_api->GetDevice(), &layoutInfo, nullptr, &m_layout) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create descriptor set layout!");
    }
}

void VulkanDescriptorSet::AllocateDescriptorSet() {
    // TODO: 需要从 DescriptorPool 分配
    // 这里简化处理
}

void VulkanDescriptorSet::DestroyResources() {
    // DescriptorSet 由 DescriptorPool 管理，这里不需要销毁
    if (m_layout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(m_api->GetDevice(), m_layout, nullptr);
        m_layout = VK_NULL_HANDLE;
    }
}

void VulkanDescriptorSet::SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset, size_t range) {
    if (!buffer) {
        m_uniformBuffers.erase(binding);
        return;
    }
    
    BufferBinding bindingInfo;
    bindingInfo.buffer = buffer;
    bindingInfo.offset = offset;
    bindingInfo.range = range;
    m_uniformBuffers[binding] = bindingInfo;
}

void VulkanDescriptorSet::SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset, size_t range) {
    if (!buffer) {
        m_storageBuffers.erase(binding);
        return;
    }
    
    BufferBinding bindingInfo;
    bindingInfo.buffer = buffer;
    bindingInfo.offset = offset;
    bindingInfo.range = range;
    m_storageBuffers[binding] = bindingInfo;
}

void VulkanDescriptorSet::SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler) {
    if (!texture) {
        m_textures.erase(binding);
        return;
    }
    
    TextureBinding bindingInfo;
    bindingInfo.texture = texture;
    if (sampler) {
        bindingInfo.sampler = reinterpret_cast<VkSampler>(m_api->CreateSampler(*sampler));
    } else {
        bindingInfo.sampler = VK_NULL_HANDLE;
    }
    m_textures[binding] = bindingInfo;
}

void VulkanDescriptorSet::SetStorageTexture(uint32_t binding, ITexture* texture) {
    if (!texture) {
        m_storageTextures.erase(binding);
        return;
    }
    
    TextureBinding bindingInfo;
    bindingInfo.texture = texture;
    bindingInfo.sampler = VK_NULL_HANDLE;
    m_storageTextures[binding] = bindingInfo;
}

bool VulkanDescriptorSet::Update() {
    std::vector<VkWriteDescriptorSet> descriptorWrites;
    
    for (const auto& [binding, info] : m_uniformBuffers) {
        auto* vkBuffer = dynamic_cast<VulkanBuffer*>(info.buffer);
        if (!vkBuffer) continue;
        
        VkDescriptorBufferInfo bufferInfo{};
        bufferInfo.buffer = vkBuffer->GetBuffer();
        bufferInfo.offset = info.offset;
        bufferInfo.range = info.range;
        
        VkWriteDescriptorSet descriptorWrite{};
        descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrite.dstSet = m_descriptorSet;
        descriptorWrite.dstBinding = binding;
        descriptorWrite.dstArrayElement = 0;
        descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptorWrite.descriptorCount = 1;
        descriptorWrite.pBufferInfo = &bufferInfo;
        descriptorWrites.push_back(descriptorWrite);
    }
    
    for (const auto& [binding, info] : m_textures) {
        auto* vkTexture = dynamic_cast<VulkanTexture*>(info.texture);
        if (!vkTexture) continue;
        
        VkDescriptorImageInfo imageInfo{};
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView = vkTexture->GetImageView();
        imageInfo.sampler = info.sampler;
        
        VkWriteDescriptorSet descriptorWrite{};
        descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrite.dstSet = m_descriptorSet;
        descriptorWrite.dstBinding = binding;
        descriptorWrite.dstArrayElement = 0;
        descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrite.descriptorCount = 1;
        descriptorWrite.pImageInfo = &imageInfo;
        descriptorWrites.push_back(descriptorWrite);
    }
    
    if (!descriptorWrites.empty()) {
        vkUpdateDescriptorSets(m_api->GetDevice(), static_cast<uint32_t>(descriptorWrites.size()),
                              descriptorWrites.data(), 0, nullptr);
    }
    
    return true;
}

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
