#include "DirectX11RenderTarget.h"
#include "DirectX11RenderAPI.h"
#include "DirectX11Texture.h"

namespace Engine {
namespace Renderer {
namespace DirectX11 {

DirectX11RenderTarget::DirectX11RenderTarget(DirectX11RenderAPI* api, const RenderTargetDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_dsv(nullptr)
{
    // 创建颜色纹理
    for (uint32_t i = 0; i < m_desc.colorBufferCount; ++i) {
        TextureDesc colorDesc;
        colorDesc.type = TextureType::Texture2D;
        colorDesc.format = m_desc.colorFormat;
        colorDesc.width = m_desc.width;
        colorDesc.height = m_desc.height;
        colorDesc.mipLevels = 1;
        colorDesc.usage = TextureUsage::RenderTarget | TextureUsage::Sampled;
        
        auto texture = std::make_unique<DirectX11Texture>(m_api, colorDesc);
        m_rtvs.push_back(texture->GetRTV());
        m_colorTextures.push_back(std::move(texture));
    }
    
    // 创建深度纹理
    if (m_desc.hasDepthStencil) {
        TextureDesc depthDesc;
        depthDesc.type = TextureType::Texture2D;
        depthDesc.format = m_desc.depthFormat;
        depthDesc.width = m_desc.width;
        depthDesc.height = m_desc.height;
        depthDesc.mipLevels = 1;
        depthDesc.usage = TextureUsage::DepthStencil | TextureUsage::Sampled;
        
        m_depthTexture = std::make_unique<DirectX11Texture>(m_api, depthDesc);
        m_dsv = m_depthTexture->GetDSV();
    }
}

DirectX11RenderTarget::~DirectX11RenderTarget() {
}

ITexture* DirectX11RenderTarget::GetColorTexture(uint32_t index) {
    if (index >= m_colorTextures.size()) return nullptr;
    return m_colorTextures[index].get();
}

ITexture* DirectX11RenderTarget::GetDepthTexture() {
    return m_depthTexture.get();
}

void DirectX11RenderTarget::Bind() const {
    m_api->GetImmediateContext()->OMSetRenderTargets(
        static_cast<UINT>(m_rtvs.size()),
        m_rtvs.data(),
        m_dsv
    );
}

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
