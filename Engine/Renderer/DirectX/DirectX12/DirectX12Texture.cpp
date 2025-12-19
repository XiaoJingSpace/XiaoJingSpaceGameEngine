#include "DirectX12Texture.h"
#include "DirectX12RenderAPI.h"
#include "DirectX12Utils.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DirectX12Texture::DirectX12Texture(DirectX12RenderAPI* api, const TextureDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_state(D3D12_RESOURCE_STATE_COMMON)
{
    CreateResource();
}

DirectX12Texture::~DirectX12Texture() {
}

void DirectX12Texture::CreateResource() {
    D3D12_RESOURCE_DESC resourceDesc = {};
    resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resourceDesc.Width = m_desc.width;
    resourceDesc.Height = m_desc.height;
    resourceDesc.DepthOrArraySize = m_desc.arrayLayers;
    resourceDesc.MipLevels = m_desc.mipLevels;
    resourceDesc.Format = ToDXGIFormat(m_desc.format);
    resourceDesc.SampleDesc.Count = 1;
    resourceDesc.SampleDesc.Quality = 0;
    resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resourceDesc.Flags = D3D12_RESOURCE_FLAG_NONE;
    
    uint32_t usageFlags = static_cast<uint32_t>(m_desc.usage);
    if (usageFlags & static_cast<uint32_t>(TextureUsage::RenderTarget)) {
        resourceDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    }
    if (usageFlags & static_cast<uint32_t>(TextureUsage::DepthStencil)) {
        resourceDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    }
    
    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;
    heapProps.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    heapProps.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    
    m_state = ToD3D12ResourceState(m_desc.usage);
    
    D3D12_CLEAR_VALUE clearValue = {};
    clearValue.Format = ToDXGIFormat(m_desc.format);
    
    HRESULT hr = m_api->GetDevice()->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        m_state,
        ((usageFlags & static_cast<uint32_t>(TextureUsage::RenderTarget)) || (usageFlags & static_cast<uint32_t>(TextureUsage::DepthStencil))) ? &clearValue : nullptr,
        IID_PPV_ARGS(&m_resource)
    );
    
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to create D3D12 texture!");
    }
}

bool DirectX12Texture::UpdateData(const void* data, uint32_t mipLevel, uint32_t arrayLayer) {
    // DirectX 12 需要使用上传堆
    // TODO: 实现完整的数据更新
    return false;
}

bool DirectX12Texture::UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                                    uint32_t width, uint32_t height, uint32_t depth,
                                    uint32_t mipLevel, uint32_t arrayLayer) {
    return false; // TODO: 实现完整的数据更新
}

bool DirectX12Texture::GenerateMipmaps() {
    // DirectX 12 需要使用计算着色器生成 mipmap
    return false; // TODO: 实现 mipmap 生成
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
