#include "DirectX12DescriptorSet.h"
#include "DirectX12RenderAPI.h"
#include "DirectX12Buffer.h"
#include "DirectX12Texture.h"

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DirectX12DescriptorSet::DirectX12DescriptorSet(DirectX12RenderAPI* api)
    : m_api(api)
{
    CreateDescriptorHeap();
}

DirectX12DescriptorSet::~DirectX12DescriptorSet() {
}

void DirectX12DescriptorSet::CreateDescriptorHeap() {
    // TODO: 创建描述符堆
    // 这里简化处理
}

void DirectX12DescriptorSet::SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset, size_t range) {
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

void DirectX12DescriptorSet::SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset, size_t range) {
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

void DirectX12DescriptorSet::SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler) {
    if (!texture) {
        m_textures.erase(binding);
        return;
    }
    
    TextureBinding bindingInfo;
    bindingInfo.texture = texture;
    bindingInfo.samplerHandle = {}; // TODO: 创建采样器描述符
    m_textures[binding] = bindingInfo;
}

void DirectX12DescriptorSet::SetStorageTexture(uint32_t binding, ITexture* texture) {
    if (!texture) {
        m_storageTextures.erase(binding);
        return;
    }
    
    TextureBinding bindingInfo;
    bindingInfo.texture = texture;
    bindingInfo.samplerHandle = {};
    m_storageTextures[binding] = bindingInfo;
}

bool DirectX12DescriptorSet::Update() {
    // DirectX 12 描述符在堆中管理，这里更新描述符
    // TODO: 实现完整的描述符更新
    return true;
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
