#include "DirectX12PipelineState.h"
#include "DirectX12RenderAPI.h"
#include "DirectX12Shader.h"
#include "DirectX12Utils.h"
#include <d3d12.h>
#include <d3dcompiler.h>
#include <stdexcept>

#pragma comment(lib, "d3dcompiler.lib")

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DirectX12PipelineState::DirectX12PipelineState(
    DirectX12RenderAPI* api,
    DirectX12Shader* vertexShader,
    DirectX12Shader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
    : m_api(api)
{
    CreateRootSignature();
    CreateGraphicsPipeline(vertexShader, fragmentShader, blendState, depthStencilState, rasterizerState);
}

DirectX12PipelineState::~DirectX12PipelineState() {
}

void DirectX12PipelineState::CreateRootSignature() {
    // 创建空的 Root Signature（简化实现）
    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    
    ComPtr<ID3DBlob> signature;
    ComPtr<ID3DBlob> error;
    
    HRESULT hr = D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, signature.GetAddressOf(), error.GetAddressOf());
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to serialize root signature!");
    }
    
    hr = m_api->GetDevice()->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature));
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to create root signature!");
    }
}

void DirectX12PipelineState::CreateGraphicsPipeline(
    DirectX12Shader* vertexShader,
    DirectX12Shader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
{
    if (!vertexShader || !fragmentShader) {
        throw std::runtime_error("Invalid shaders for pipeline!");
    }
    
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature = m_rootSignature.Get();
    psoDesc.VS = vertexShader->GetBytecode();
    psoDesc.PS = fragmentShader->GetBytecode();
    psoDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    psoDesc.SampleMask = UINT_MAX;
    psoDesc.RasterizerState.FillMode = ToD3D12FillMode(rasterizerState.polygonMode);
    psoDesc.RasterizerState.CullMode = ToD3D12CullMode(rasterizerState.cullMode);
    psoDesc.RasterizerState.FrontCounterClockwise = rasterizerState.frontFaceCCW ? TRUE : FALSE;
    psoDesc.DepthStencilState.DepthEnable = depthStencilState.depthTest ? TRUE : FALSE;
    psoDesc.DepthStencilState.DepthWriteMask = depthStencilState.depthWrite ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
    psoDesc.DepthStencilState.DepthFunc = ToD3D12ComparisonFunc(depthStencilState.depthCompare);
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.SampleDesc.Count = 1;
    
    if (FAILED(m_api->GetDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&m_pipelineState)))) {
        throw std::runtime_error("Failed to create graphics pipeline state!");
    }
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
