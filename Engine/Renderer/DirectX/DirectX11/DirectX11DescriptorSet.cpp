#include "DirectX11DescriptorSet.h"
#include "DirectX11RenderAPI.h"
#include "DirectX11Buffer.h"
#include "DirectX11Texture.h"
#include "DirectX11Utils.h"

namespace Engine {
namespace Renderer {
namespace DirectX11 {

DirectX11DescriptorSet::DirectX11DescriptorSet(DirectX11RenderAPI* api)
    : m_api(api)
{
}

DirectX11DescriptorSet::~DirectX11DescriptorSet() {
}

void DirectX11DescriptorSet::SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset, size_t range) {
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

void DirectX11DescriptorSet::SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset, size_t range) {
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

void DirectX11DescriptorSet::SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler) {
    if (!texture) {
        m_textures.erase(binding);
        return;
    }
    
    TextureBinding bindingInfo;
    bindingInfo.texture = texture;
    bindingInfo.sampler = nullptr; // TODO: 创建采样器
    m_textures[binding] = bindingInfo;
}

void DirectX11DescriptorSet::SetStorageTexture(uint32_t binding, ITexture* texture) {
    if (!texture) {
        m_storageTextures.erase(binding);
        return;
    }
    
    TextureBinding bindingInfo;
    bindingInfo.texture = texture;
    bindingInfo.sampler = nullptr;
    m_storageTextures[binding] = bindingInfo;
}

void DirectX11DescriptorSet::Bind() const {
    // 绑定 Constant Buffers
    for (const auto& [binding, info] : m_uniformBuffers) {
        auto* dx11Buffer = dynamic_cast<DirectX11Buffer*>(info.buffer);
        if (dx11Buffer) {
            ID3D11Buffer* buffer = dx11Buffer->GetBuffer();
            m_api->GetImmediateContext()->VSSetConstantBuffers(binding, 1, &buffer);
            m_api->GetImmediateContext()->PSSetConstantBuffers(binding, 1, &buffer);
        }
    }
    
    // 绑定纹理
    for (const auto& [binding, info] : m_textures) {
        auto* dx11Texture = dynamic_cast<DirectX11Texture*>(info.texture);
        if (dx11Texture && dx11Texture->GetSRV()) {
            ID3D11ShaderResourceView* srv = dx11Texture->GetSRV();
            m_api->GetImmediateContext()->PSSetShaderResources(binding, 1, &srv);
            
            if (info.sampler) {
                m_api->GetImmediateContext()->PSSetSamplers(binding, 1, &info.sampler);
            }
        }
    }
}

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
