#include "DirectX11Buffer.h"
#include "DirectX11RenderAPI.h"
#include "DirectX11Utils.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace DirectX11 {

DirectX11Buffer::DirectX11Buffer(DirectX11RenderAPI* api, const BufferDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_mapped(false)
{
    CreateBuffer();
}

DirectX11Buffer::~DirectX11Buffer() {
    if (m_mapped) {
        Unmap();
    }
}

void DirectX11Buffer::CreateBuffer() {
    D3D11_BUFFER_DESC bufferDesc = {};
    bufferDesc.ByteWidth = static_cast<UINT>(m_desc.size);
    bufferDesc.Usage = ToD3D11Usage(m_desc.usage);
    bufferDesc.BindFlags = 0;
    
    switch (m_desc.type) {
        case BufferType::Vertex:
            bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
            break;
        case BufferType::Index:
            bufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
            break;
        case BufferType::Uniform:
            bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            bufferDesc.ByteWidth = (bufferDesc.ByteWidth + 15) & ~15; // 16字节对齐
            break;
        case BufferType::Storage:
            bufferDesc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
            break;
    }
    
    bufferDesc.CPUAccessFlags = (static_cast<uint32_t>(m_desc.usage) & static_cast<uint32_t>(BufferUsage::Mapped)) ? D3D11_CPU_ACCESS_WRITE : 0;
    bufferDesc.MiscFlags = 0;
    bufferDesc.StructureByteStride = 0;
    
    D3D11_SUBRESOURCE_DATA* initData = nullptr;
    D3D11_SUBRESOURCE_DATA subresourceData = {};
    if (m_desc.initialData) {
        subresourceData.pSysMem = m_desc.initialData;
        subresourceData.SysMemPitch = 0;
        subresourceData.SysMemSlicePitch = 0;
        initData = &subresourceData;
    }
    
    HRESULT hr = m_api->GetDevice()->CreateBuffer(&bufferDesc, initData, m_buffer.GetAddressOf());
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to create D3D11 buffer!");
    }
}

bool DirectX11Buffer::UpdateData(const void* data, size_t offset, size_t size) {
    if (!data) return false;
    
    size_t updateSize = (size == 0) ? m_desc.size - offset : size;
    if (offset + updateSize > m_desc.size) return false;
    
    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = m_api->GetImmediateContext()->Map(m_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (FAILED(hr)) return false;
    
    memcpy(static_cast<uint8_t*>(mapped.pData) + offset, data, updateSize);
    m_api->GetImmediateContext()->Unmap(m_buffer.Get(), 0);
    
    return true;
}

void* DirectX11Buffer::Map(BufferUsage usage) {
    if (m_mapped) return nullptr;
    
    D3D11_MAP mapType = D3D11_MAP_WRITE_DISCARD;
    uint32_t usageFlags = static_cast<uint32_t>(usage);
    if (usageFlags & static_cast<uint32_t>(BufferUsage::Dynamic)) {
        mapType = D3D11_MAP_WRITE_DISCARD;
    } else {
        mapType = D3D11_MAP_WRITE_NO_OVERWRITE;
    }
    
    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = m_api->GetImmediateContext()->Map(m_buffer.Get(), 0, mapType, 0, &mapped);
    if (FAILED(hr)) return nullptr;
    
    m_mapped = true;
    return mapped.pData;
}

void DirectX11Buffer::Unmap() {
    if (m_mapped) {
        m_api->GetImmediateContext()->Unmap(m_buffer.Get(), 0);
        m_mapped = false;
    }
}

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
