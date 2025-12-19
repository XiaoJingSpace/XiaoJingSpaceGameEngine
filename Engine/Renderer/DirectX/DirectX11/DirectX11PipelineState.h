#pragma once

#include "../../RenderAPI.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <memory>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX11 {

class DirectX11RenderAPI;
class DirectX11Shader;

/**
 * DirectX 11 管线状态实现
 */
class DirectX11PipelineState : public IPipelineState {
public:
    DirectX11PipelineState(
        DirectX11RenderAPI* api,
        DirectX11Shader* vertexShader,
        DirectX11Shader* fragmentShader,
        const BlendState& blendState,
        const DepthStencilState& depthStencilState,
        const RasterizerState& rasterizerState
    );
    ~DirectX11PipelineState() override;

    // IPipelineState interface
    bool IsValid() const override;
    void* GetNativeHandle() const override { return nullptr; }

    // DirectX 11 specific
    void Apply() const;

private:
    DirectX11RenderAPI* m_api;
    DirectX11Shader* m_vertexShader;
    DirectX11Shader* m_fragmentShader;
    
    ComPtr<ID3D11BlendState> m_blendState;
    ComPtr<ID3D11DepthStencilState> m_depthStencilState;
    ComPtr<ID3D11RasterizerState> m_rasterizerState;
    ComPtr<ID3D11InputLayout> m_inputLayout;
    
    BlendState m_blendStateDesc;
    DepthStencilState m_depthStencilStateDesc;
    RasterizerState m_rasterizerStateDesc;
    
    void CreateBlendState();
    void CreateDepthStencilState();
    void CreateRasterizerState();
};

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
