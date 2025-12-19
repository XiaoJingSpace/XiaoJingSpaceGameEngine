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
 * DirectX 11 纹理实现
 */
class DirectX11Texture : public ITexture {
public:
    DirectX11Texture(DirectX11RenderAPI* api, const TextureDesc& desc);
    virtual ~DirectX11Texture() override;

    // ITexture interface
    const TextureDesc& GetDesc() const override { return m_desc; }
    void* GetNativeHandle() const override { return m_texture.Get(); }
    
    bool UpdateData(const void* data, uint32_t mipLevel = 0, uint32_t arrayLayer = 0) override;
    bool UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                       uint32_t width, uint32_t height, uint32_t depth,
                       uint32_t mipLevel = 0, uint32_t arrayLayer = 0) override;
    
    bool GenerateMipmaps() override;

    // DirectX 11 specific
    ID3D11Texture2D* GetTexture() const { return m_texture.Get(); }
    ID3D11ShaderResourceView* GetSRV() const { return m_srv.Get(); }
    ID3D11RenderTargetView* GetRTV() const { return m_rtv.Get(); }
    ID3D11DepthStencilView* GetDSV() const { return m_dsv.Get(); }

private:
    DirectX11RenderAPI* m_api;
    TextureDesc m_desc;
    ComPtr<ID3D11Texture2D> m_texture;
    ComPtr<ID3D11ShaderResourceView> m_srv;
    ComPtr<ID3D11RenderTargetView> m_rtv;
    ComPtr<ID3D11DepthStencilView> m_dsv;
    
    void CreateTexture();
    void CreateViews();
};

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
