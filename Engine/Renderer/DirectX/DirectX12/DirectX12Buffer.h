#pragma once

#include "../../RenderAPI.h"
#include <d3d12.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX12 {

class DirectX12RenderAPI;

/**
 * DirectX 12 缓冲区实现
 */
class DirectX12Buffer : public IBuffer {
public:
    DirectX12Buffer(DirectX12RenderAPI* api, const BufferDesc& desc);
    ~DirectX12Buffer() override;

    // IBuffer interface
    const BufferDesc& GetDesc() const override { return m_desc; }
    size_t GetSize() const override { return m_desc.size; }
    void* GetNativeHandle() const override { return m_resource.Get(); }
    
    bool UpdateData(const void* data, size_t offset = 0, size_t size = 0) override;
    
    void* Map(BufferUsage usage) override;
    void Unmap() override;

    // DirectX 12 specific
    ID3D12Resource* GetResource() const { return m_resource.Get(); }
    D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const;

private:
    DirectX12RenderAPI* m_api;
    BufferDesc m_desc;
    ComPtr<ID3D12Resource> m_resource;
    ComPtr<ID3D12Resource> m_uploadBuffer; // 用于上传
    void* m_mapped;
    
    void CreateResource();
};

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
