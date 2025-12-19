#include "DirectX12Buffer.h"
#include "DirectX12RenderAPI.h"
#include "DirectX12Utils.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DirectX12Buffer::DirectX12Buffer(DirectX12RenderAPI* api, const BufferDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_mapped(nullptr)
{
    CreateResource();
}

DirectX12Buffer::~DirectX12Buffer() {
    if (m_mapped) {
        Unmap();
    }
}

void DirectX12Buffer::CreateResource() {
    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = ToD3D12HeapType(m_desc.usage);
    heapProps.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    heapProps.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    
    D3D12_RESOURCE_DESC resourceDesc = {};
    resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resourceDesc.Width = m_desc.size;
    resourceDesc.Height = 1;
    resourceDesc.DepthOrArraySize = 1;
    resourceDesc.MipLevels = 1;
    resourceDesc.Format = DXGI_FORMAT_UNKNOWN;
    resourceDesc.SampleDesc.Count = 1;
    resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    resourceDesc.Flags = D3D12_RESOURCE_FLAG_NONE;
    
    D3D12_RESOURCE_STATES initialState = D3D12_RESOURCE_STATE_COMMON;
    if (m_desc.type == BufferType::Vertex) {
        initialState = D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
    } else if (m_desc.type == BufferType::Index) {
        initialState = D3D12_RESOURCE_STATE_INDEX_BUFFER;
    }
    
    HRESULT hr = m_api->GetDevice()->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        initialState,
        nullptr,
        IID_PPV_ARGS(&m_resource)
    );
    
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to create D3D12 buffer!");
    }
    
    if (m_desc.initialData) {
        UpdateData(m_desc.initialData, 0, m_desc.size);
    }
}

bool DirectX12Buffer::UpdateData(const void* data, size_t offset, size_t size) {
    if (!data) return false;
    
    size_t updateSize = (size == 0) ? m_desc.size - offset : size;
    if (offset + updateSize > m_desc.size) return false;
    
    // DirectX 12 需要使用上传堆或 Map
    // TODO: 实现完整的数据更新
    return false;
}

void* DirectX12Buffer::Map(BufferUsage usage) {
    if (m_mapped) return m_mapped;
    
    D3D12_RANGE readRange = {0, 0};
    D3D12_RANGE writeRange = {0, m_desc.size};
    
    if (FAILED(m_resource->Map(0, &readRange, &m_mapped))) {
        return nullptr;
    }
    
    return m_mapped;
}

void DirectX12Buffer::Unmap() {
    if (m_mapped) {
        D3D12_RANGE writtenRange = {0, m_desc.size};
        m_resource->Unmap(0, &writtenRange);
        m_mapped = nullptr;
    }
}

D3D12_GPU_VIRTUAL_ADDRESS DirectX12Buffer::GetGPUVirtualAddress() const {
    return m_resource->GetGPUVirtualAddress();
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
