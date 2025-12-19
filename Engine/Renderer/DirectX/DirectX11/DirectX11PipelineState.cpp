#include "DirectX11PipelineState.h"
#include "DirectX11RenderAPI.h"
#include "DirectX11Shader.h"
#include "DirectX11Utils.h"

namespace Engine {
namespace Renderer {
namespace DirectX11 {

DirectX11PipelineState::DirectX11PipelineState(
    DirectX11RenderAPI* api,
    DirectX11Shader* vertexShader,
    DirectX11Shader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
    : m_api(api)
    , m_vertexShader(vertexShader)
    , m_fragmentShader(fragmentShader)
    , m_blendStateDesc(blendState)
    , m_depthStencilStateDesc(depthStencilState)
    , m_rasterizerStateDesc(rasterizerState)
{
    CreateBlendState();
    CreateDepthStencilState();
    CreateRasterizerState();
}

DirectX11PipelineState::~DirectX11PipelineState() {
}

void DirectX11PipelineState::CreateBlendState() {
    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = m_blendStateDesc.enable ? TRUE : FALSE;
    blendDesc.RenderTarget[0].SrcBlend = ToD3D11Blend(m_blendStateDesc.srcColor);
    blendDesc.RenderTarget[0].DestBlend = ToD3D11Blend(m_blendStateDesc.dstColor);
    blendDesc.RenderTarget[0].BlendOp = ToD3D11BlendOp(m_blendStateDesc.colorOp);
    blendDesc.RenderTarget[0].SrcBlendAlpha = ToD3D11Blend(m_blendStateDesc.srcAlpha);
    blendDesc.RenderTarget[0].DestBlendAlpha = ToD3D11Blend(m_blendStateDesc.dstAlpha);
    blendDesc.RenderTarget[0].BlendOpAlpha = ToD3D11BlendOp(m_blendStateDesc.alphaOp);
    blendDesc.RenderTarget[0].RenderTargetWriteMask = 
        (m_blendStateDesc.writeR ? D3D11_COLOR_WRITE_ENABLE_RED : 0) |
        (m_blendStateDesc.writeG ? D3D11_COLOR_WRITE_ENABLE_GREEN : 0) |
        (m_blendStateDesc.writeB ? D3D11_COLOR_WRITE_ENABLE_BLUE : 0) |
        (m_blendStateDesc.writeA ? D3D11_COLOR_WRITE_ENABLE_ALPHA : 0);
    
    m_api->GetDevice()->CreateBlendState(&blendDesc, m_blendState.GetAddressOf());
}

void DirectX11PipelineState::CreateDepthStencilState() {
    D3D11_DEPTH_STENCIL_DESC depthStencilDesc = {};
    depthStencilDesc.DepthEnable = m_depthStencilStateDesc.depthTest ? TRUE : FALSE;
    depthStencilDesc.DepthWriteMask = m_depthStencilStateDesc.depthWrite ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
    depthStencilDesc.DepthFunc = ToD3D11ComparisonFunc(m_depthStencilStateDesc.depthCompare);
    depthStencilDesc.StencilEnable = m_depthStencilStateDesc.stencilTest ? TRUE : FALSE;
    depthStencilDesc.StencilReadMask = m_depthStencilStateDesc.stencilReadMask;
    depthStencilDesc.StencilWriteMask = m_depthStencilStateDesc.stencilWriteMask;
    
    depthStencilDesc.FrontFace.StencilFailOp = static_cast<D3D11_STENCIL_OP>(m_depthStencilStateDesc.stencilFrontFail);
    depthStencilDesc.FrontFace.StencilDepthFailOp = static_cast<D3D11_STENCIL_OP>(m_depthStencilStateDesc.stencilFrontDepthFail);
    depthStencilDesc.FrontFace.StencilPassOp = static_cast<D3D11_STENCIL_OP>(m_depthStencilStateDesc.stencilFrontPass);
    depthStencilDesc.FrontFace.StencilFunc = ToD3D11ComparisonFunc(m_depthStencilStateDesc.stencilFrontCompare);
    
    depthStencilDesc.BackFace.StencilFailOp = static_cast<D3D11_STENCIL_OP>(m_depthStencilStateDesc.stencilBackFail);
    depthStencilDesc.BackFace.StencilDepthFailOp = static_cast<D3D11_STENCIL_OP>(m_depthStencilStateDesc.stencilBackDepthFail);
    depthStencilDesc.BackFace.StencilPassOp = static_cast<D3D11_STENCIL_OP>(m_depthStencilStateDesc.stencilBackPass);
    depthStencilDesc.BackFace.StencilFunc = ToD3D11ComparisonFunc(m_depthStencilStateDesc.stencilBackCompare);
    
    m_api->GetDevice()->CreateDepthStencilState(&depthStencilDesc, m_depthStencilState.GetAddressOf());
}

void DirectX11PipelineState::CreateRasterizerState() {
    D3D11_RASTERIZER_DESC rasterizerDesc = {};
    rasterizerDesc.FillMode = ToD3D11FillMode(m_rasterizerStateDesc.polygonMode);
    rasterizerDesc.CullMode = ToD3D11CullMode(m_rasterizerStateDesc.cullMode);
    rasterizerDesc.FrontCounterClockwise = m_rasterizerStateDesc.frontFaceCCW ? TRUE : FALSE;
    rasterizerDesc.DepthBias = 0;
    rasterizerDesc.DepthBiasClamp = 0.0f;
    rasterizerDesc.SlopeScaledDepthBias = 0.0f;
    rasterizerDesc.DepthClipEnable = m_rasterizerStateDesc.depthClip ? TRUE : FALSE;
    rasterizerDesc.ScissorEnable = m_rasterizerStateDesc.scissorTest ? TRUE : FALSE;
    rasterizerDesc.MultisampleEnable = FALSE;
    rasterizerDesc.AntialiasedLineEnable = FALSE;
    
    m_api->GetDevice()->CreateRasterizerState(&rasterizerDesc, m_rasterizerState.GetAddressOf());
}

bool DirectX11PipelineState::IsValid() const {
    return m_blendState && m_depthStencilState && m_rasterizerState;
}

void DirectX11PipelineState::Apply() const {
    if (m_vertexShader) {
        m_api->GetImmediateContext()->VSSetShader(m_vertexShader->GetVertexShader(), nullptr, 0);
    }
    if (m_fragmentShader) {
        m_api->GetImmediateContext()->PSSetShader(m_fragmentShader->GetPixelShader(), nullptr, 0);
    }
    
    float blendFactor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    m_api->GetImmediateContext()->OMSetBlendState(m_blendState.Get(), blendFactor, 0xffffffff);
    m_api->GetImmediateContext()->OMSetDepthStencilState(m_depthStencilState.Get(), 0);
    m_api->GetImmediateContext()->RSSetState(m_rasterizerState.Get());
}

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
