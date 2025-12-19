#pragma once

#include "../../RenderAPI.h"
#include <d3d11.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX11 {

class DirectX11RenderAPI;

/**
 * DirectX 11 缓冲区实现
 */
class DirectX11Buffer : public IBuffer {
public:
    DirectX11Buffer(DirectX11RenderAPI* api, const BufferDesc& desc);
    ~DirectX11Buffer() override;

    // IBuffer interface
    const BufferDesc& GetDesc() const override { return m_desc; }
    size_t GetSize() const override { return m_desc.size; }
    void* GetNativeHandle() const override { return m_buffer.Get(); }
    
    bool UpdateData(const void* data, size_t offset = 0, size_t size = 0) override;
    
    void* Map(BufferUsage usage) override;
    void Unmap() override;

    // DirectX 11 specific
    ID3D11Buffer* GetBuffer() const { return m_buffer.Get(); }

private:
    DirectX11RenderAPI* m_api;
    BufferDesc m_desc;
    ComPtr<ID3D11Buffer> m_buffer;
    bool m_mapped;
    
    void CreateBuffer();
};

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
