#pragma once

#include "../../RenderAPI.h"
#include <d3d12.h>
#include <wrl/client.h>
#include <unordered_map>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX12 {

class DirectX12RenderAPI;

/**
 * DirectX 12 描述符集实现
 */
class DirectX12DescriptorSet : public IDescriptorSet {
public:
    DirectX12DescriptorSet(DirectX12RenderAPI* api);
    ~DirectX12DescriptorSet() override;

    // IDescriptorSet interface
    void SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) override;
    void SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset = 0, size_t range = 0) override;
    void SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler = nullptr) override;
    void SetStorageTexture(uint32_t binding, ITexture* texture) override;
    
    bool Update() override;
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(m_descriptorHeap.Get()); }

    // DirectX 12 specific
    ID3D12DescriptorHeap* GetDescriptorHeap() const { return m_descriptorHeap.Get(); }

private:
    DirectX12RenderAPI* m_api;
    ComPtr<ID3D12DescriptorHeap> m_descriptorHeap;
    
    struct BufferBinding {
        IBuffer* buffer;
        size_t offset;
        size_t range;
    };
    
    struct TextureBinding {
        ITexture* texture;
        D3D12_CPU_DESCRIPTOR_HANDLE samplerHandle;
    };
    
    std::unordered_map<uint32_t, BufferBinding> m_uniformBuffers;
    std::unordered_map<uint32_t, BufferBinding> m_storageBuffers;
    std::unordered_map<uint32_t, TextureBinding> m_textures;
    std::unordered_map<uint32_t, TextureBinding> m_storageTextures;
    
    void CreateDescriptorHeap();
};

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
