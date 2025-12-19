#pragma once

#include "../RenderAPI.h"
#include <unordered_map>
#include <memory>

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL 描述符集实现
 * OpenGL 使用 UBO 和纹理绑定，这里主要管理绑定信息
 */
class OpenGLDescriptorSet : public IDescriptorSet {
public:
    OpenGLDescriptorSet();
    ~OpenGLDescriptorSet() override;

    // IDescriptorSet interface
    void SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) override;
    void SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) override;
    void SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler = nullptr) override;
    void SetStorageTexture(uint32_t binding, ITexture* texture) override;
    
    bool Update() override { return true; } // OpenGL 立即绑定，无需更新
    void* GetNativeHandle() const override { return nullptr; } // OpenGL 不需要句柄

    // OpenGL specific
    void Bind() const;

private:
    struct UniformBufferBinding {
        IBuffer* buffer;
        size_t offset;
        size_t range;
    };
    
    struct TextureBinding {
        ITexture* texture;
        std::unique_ptr<SamplerDesc> sampler;
        
        // Default constructor
        TextureBinding() : texture(nullptr), sampler(nullptr) {}
        
        // Move constructor
        TextureBinding(TextureBinding&& other) noexcept
            : texture(other.texture), sampler(std::move(other.sampler)) {
            other.texture = nullptr;
        }
        
        // Move assignment
        TextureBinding& operator=(TextureBinding&& other) noexcept {
            if (this != &other) {
                texture = other.texture;
                sampler = std::move(other.sampler);
                other.texture = nullptr;
            }
            return *this;
        }
        
        // Delete copy constructor and assignment (non-copyable due to unique_ptr)
        TextureBinding(const TextureBinding&) = delete;
        TextureBinding& operator=(const TextureBinding&) = delete;
    };
    
    std::unordered_map<uint32_t, UniformBufferBinding> m_uniformBuffers;
    std::unordered_map<uint32_t, UniformBufferBinding> m_storageBuffers;
    std::unordered_map<uint32_t, TextureBinding> m_textures;
    std::unordered_map<uint32_t, TextureBinding> m_storageTextures;
};

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
