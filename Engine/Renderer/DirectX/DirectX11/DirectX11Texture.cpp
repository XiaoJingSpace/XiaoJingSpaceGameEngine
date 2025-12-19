#include "DirectX11Texture.h"
#include "DirectX11RenderAPI.h"
#include "DirectX11Utils.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace DirectX11 {

DirectX11Texture::DirectX11Texture(DirectX11RenderAPI* api, const TextureDesc& desc)
    : m_api(api)
    , m_desc(desc)
{
    CreateTexture();
    CreateViews();
}

DirectX11Texture::~DirectX11Texture() {
}

void DirectX11Texture::CreateTexture() {
    D3D11_TEXTURE2D_DESC textureDesc = {};
    textureDesc.Width = m_desc.width;
    textureDesc.Height = m_desc.height;
    textureDesc.MipLevels = m_desc.mipLevels;
    textureDesc.ArraySize = m_desc.arrayLayers;
    textureDesc.Format = ToDXGIFormat(m_desc.format);
    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = ToD3D11BindFlags(m_desc.usage);
    textureDesc.CPUAccessFlags = 0;
    textureDesc.MiscFlags = 0;
    
    D3D11_SUBRESOURCE_DATA* initData = nullptr;
    D3D11_SUBRESOURCE_DATA subresourceData = {};
    if (m_desc.type == TextureType::Texture2D && m_desc.width > 0 && m_desc.height > 0) {
        // TODO: 处理初始数据
    }
    
    HRESULT hr = m_api->GetDevice()->CreateTexture2D(&textureDesc, initData, m_texture.GetAddressOf());
    if (FAILED(hr)) {
        throw ::std::runtime_error("Failed to create D3D11 texture!");
    }
}

void DirectX11Texture::CreateViews() {
    uint32_t usageFlags = static_cast<uint32_t>(m_desc.usage);
    if (usageFlags & static_cast<uint32_t>(TextureUsage::Sampled)) {
        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = ToDXGIFormat(m_desc.format);
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = m_desc.mipLevels;
        srvDesc.Texture2D.MostDetailedMip = 0;
        
        m_api->GetDevice()->CreateShaderResourceView(m_texture.Get(), &srvDesc, m_srv.GetAddressOf());
    }
    
    if (usageFlags & static_cast<uint32_t>(TextureUsage::RenderTarget)) {
        D3D11_RENDER_TARGET_VIEW_DESC rtvDesc = {};
        rtvDesc.Format = ToDXGIFormat(m_desc.format);
        rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
        
        m_api->GetDevice()->CreateRenderTargetView(m_texture.Get(), &rtvDesc, m_rtv.GetAddressOf());
    }
    
    if (usageFlags & static_cast<uint32_t>(TextureUsage::DepthStencil)) {
        D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
        dsvDesc.Format = ToDXGIFormat(m_desc.format);
        dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        
        m_api->GetDevice()->CreateDepthStencilView(m_texture.Get(), &dsvDesc, m_dsv.GetAddressOf());
    }
}

bool DirectX11Texture::UpdateData(const void* data, uint32_t mipLevel, uint32_t arrayLayer) {
    if (!data) return false;
    
    m_api->GetImmediateContext()->UpdateSubresource(
        m_texture.Get(),
        D3D11CalcSubresource(mipLevel, arrayLayer, m_desc.mipLevels),
        nullptr,
        data,
        0,
        0
    );
    
    return true;
}

bool DirectX11Texture::UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                                    uint32_t width, uint32_t height, uint32_t depth,
                                    uint32_t mipLevel, uint32_t arrayLayer) {
    if (!data) return false;
    
    D3D11_BOX box = {};
    box.left = x;
    box.top = y;
    box.front = z;
    box.right = x + width;
    box.bottom = y + height;
    box.back = z + depth;
    
    m_api->GetImmediateContext()->UpdateSubresource(
        m_texture.Get(),
        D3D11CalcSubresource(mipLevel, arrayLayer, m_desc.mipLevels),
        &box,
        data,
        0,
        0
    );
    
    return true;
}

bool DirectX11Texture::GenerateMipmaps() {
    if (m_srv) {
        m_api->GetImmediateContext()->GenerateMips(m_srv.Get());
        return true;
    }
    return false;
}

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
