#pragma once

#include "../../RenderAPI.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <memory>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX11 {

class DirectX11RenderAPI;
class DirectX11Texture;

/**
 * DirectX 11 渲染目标实现
 */
class DirectX11RenderTarget : public IRenderTarget {
public:
    DirectX11RenderTarget(DirectX11RenderAPI* api, const RenderTargetDesc& desc);
    ~DirectX11RenderTarget() override;

    // IRenderTarget interface
    const RenderTargetDesc& GetDesc() const override { return m_desc; }
    uint32_t GetWidth() const override { return m_desc.width; }
    uint32_t GetHeight() const override { return m_desc.height; }
    
    ITexture* GetColorTexture(uint32_t index = 0) override;
    ITexture* GetDepthTexture() override;
    
    void* GetNativeHandle() const override { return nullptr; }

    // DirectX 11 specific
    void Bind() const;

private:
    DirectX11RenderAPI* m_api;
    RenderTargetDesc m_desc;
    std::vector<std::unique_ptr<DirectX11Texture>> m_colorTextures;
    std::unique_ptr<DirectX11Texture> m_depthTexture;
    std::vector<ID3D11RenderTargetView*> m_rtvs;
    ID3D11DepthStencilView* m_dsv;
};

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
