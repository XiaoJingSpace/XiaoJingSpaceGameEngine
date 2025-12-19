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
 * DirectX 12 纹理实现
 */
class DirectX12Texture : public ITexture {
public:
    DirectX12Texture(DirectX12RenderAPI* api, const TextureDesc& desc);
    ~DirectX12Texture() override;

    // ITexture interface
    const TextureDesc& GetDesc() const override { return m_desc; }
    void* GetNativeHandle() const override { return m_resource.Get(); }
    
    bool UpdateData(const void* data, uint32_t mipLevel = 0, uint32_t arrayLayer = 0) override;
    bool UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                       uint32_t width, uint32_t height, uint32_t depth,
                       uint32_t mipLevel = 0, uint32_t arrayLayer = 0) override;
    
    bool GenerateMipmaps() override;

    // DirectX 12 specific
    ID3D12Resource* GetResource() const { return m_resource.Get(); }
    D3D12_RESOURCE_STATES GetState() const { return m_state; }
    void SetState(D3D12_RESOURCE_STATES state) { m_state = state; }

private:
    DirectX12RenderAPI* m_api;
    TextureDesc m_desc;
    ComPtr<ID3D12Resource> m_resource;
    D3D12_RESOURCE_STATES m_state;
    
    void CreateResource();
};

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
