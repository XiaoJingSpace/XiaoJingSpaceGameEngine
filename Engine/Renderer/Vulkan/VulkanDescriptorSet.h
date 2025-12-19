#pragma once

#include "../RenderAPI.h"
#include <vulkan/vulkan.h>
#include <unordered_map>

namespace Engine {
namespace Renderer {
namespace Vulkan {

class VulkanRenderAPI;

/**
 * Vulkan 描述符集实现
 */
class VulkanDescriptorSet : public IDescriptorSet {
public:
    VulkanDescriptorSet(VulkanRenderAPI* api);
    ~VulkanDescriptorSet() override;

    // IDescriptorSet interface
    void SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) override;
    void SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) override;
    void SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler = nullptr) override;
    void SetStorageTexture(uint32_t binding, ITexture* texture) override;
    
    bool Update() override;
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(m_descriptorSet); }

    // Vulkan specific
    VkDescriptorSet GetDescriptorSet() const { return m_descriptorSet; }
    VkDescriptorSetLayout GetLayout() const { return m_layout; }

private:
    VulkanRenderAPI* m_api;
    VkDescriptorSet m_descriptorSet;
    VkDescriptorSetLayout m_layout;
    
    struct BufferBinding {
        IBuffer* buffer;
        size_t offset;
        size_t range;
    };
    
    struct TextureBinding {
        ITexture* texture;
        VkSampler sampler;
    };
    
    std::unordered_map<uint32_t, BufferBinding> m_uniformBuffers;
    std::unordered_map<uint32_t, BufferBinding> m_storageBuffers;
    std::unordered_map<uint32_t, TextureBinding> m_textures;
    std::unordered_map<uint32_t, TextureBinding> m_storageTextures;
    
    void CreateDescriptorSetLayout();
    void AllocateDescriptorSet();
    void DestroyResources();
};

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
