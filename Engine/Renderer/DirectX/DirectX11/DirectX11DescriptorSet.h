#pragma once

#include "../../RenderAPI.h"
#include <d3d11.h>
#include <unordered_map>

namespace Engine {
namespace Renderer {
namespace DirectX11 {

class DirectX11RenderAPI;

/**
 * DirectX 11 描述符集实现
 * DirectX 11 使用分离的绑定，这里主要管理绑定信息
 */
class DirectX11DescriptorSet : public IDescriptorSet {
public:
    DirectX11DescriptorSet(DirectX11RenderAPI* api);
    ~DirectX11DescriptorSet() override;

    // IDescriptorSet interface
    void SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) override;
    void SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) override;
    void SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler = nullptr) override;
    void SetStorageTexture(uint32_t binding, ITexture* texture) override;
    
    bool Update() override { return true; } // DirectX 11 立即绑定
    void* GetNativeHandle() const override { return nullptr; }

    // DirectX 11 specific
    void Bind() const;

private:
    DirectX11RenderAPI* m_api;
    
    struct BufferBinding {
        IBuffer* buffer;
        size_t offset;
        size_t range;
    };
    
    struct TextureBinding {
        ITexture* texture;
        ID3D11SamplerState* sampler;
    };
    
    std::unordered_map<uint32_t, BufferBinding> m_uniformBuffers;
    std::unordered_map<uint32_t, BufferBinding> m_storageBuffers;
    std::unordered_map<uint32_t, TextureBinding> m_textures;
    std::unordered_map<uint32_t, TextureBinding> m_storageTextures;
};

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
