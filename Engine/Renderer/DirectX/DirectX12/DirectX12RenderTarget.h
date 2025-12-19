#pragma once

#include "../../RenderAPI.h"
#include <d3d12.h>
#include <wrl/client.h>
#include <memory>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX12 {

class DirectX12RenderAPI;
class DirectX12Texture;

/**
 * DirectX 12 渲染目标实现
 */
class DirectX12RenderTarget : public IRenderTarget {
public:
    DirectX12RenderTarget(DirectX12RenderAPI* api, const RenderTargetDesc& desc);
    ~DirectX12RenderTarget() override;

    // IRenderTarget interface
    const RenderTargetDesc& GetDesc() const override { return m_desc; }
    uint32_t GetWidth() const override { return m_desc.width; }
    uint32_t GetHeight() const override { return m_desc.height; }
    
    ITexture* GetColorTexture(uint32_t index = 0) override;
    ITexture* GetDepthTexture() override;
    
    void* GetNativeHandle() const override { return nullptr; }

    // DirectX 12 specific
    const std::vector<D3D12_CPU_DESCRIPTOR_HANDLE>& GetRTVHandles() const { return m_rtvHandles; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetDSVHandle() const { return m_dsvHandle; }

private:
    DirectX12RenderAPI* m_api;
    RenderTargetDesc m_desc;
    std::vector<std::unique_ptr<DirectX12Texture>> m_colorTextures;
    std::unique_ptr<DirectX12Texture> m_depthTexture;
    std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> m_rtvHandles;
    D3D12_CPU_DESCRIPTOR_HANDLE m_dsvHandle;
};

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
