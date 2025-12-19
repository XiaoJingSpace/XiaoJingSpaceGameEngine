#pragma once

#include "../../RenderAPI.h"
#include <d3d12.h>
#include <wrl/client.h>
#include <memory>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX12 {

class DirectX12RenderAPI;
class DirectX12Shader;

/**
 * DirectX 12 管线状态实现
 */
class DirectX12PipelineState : public IPipelineState {
public:
    DirectX12PipelineState(
        DirectX12RenderAPI* api,
        DirectX12Shader* vertexShader,
        DirectX12Shader* fragmentShader,
        const BlendState& blendState,
        const DepthStencilState& depthStencilState,
        const RasterizerState& rasterizerState
    );
    ~DirectX12PipelineState() override;

    // IPipelineState interface
    bool IsValid() const override { return m_pipelineState != nullptr; }
    void* GetNativeHandle() const override { return m_pipelineState.Get(); }

    // DirectX 12 specific
    ID3D12PipelineState* GetPipelineState() const { return m_pipelineState.Get(); }
    ID3D12RootSignature* GetRootSignature() const { return m_rootSignature.Get(); }

private:
    DirectX12RenderAPI* m_api;
    ComPtr<ID3D12PipelineState> m_pipelineState;
    ComPtr<ID3D12RootSignature> m_rootSignature;
    
    void CreateRootSignature();
    void CreateGraphicsPipeline(
        DirectX12Shader* vertexShader,
        DirectX12Shader* fragmentShader,
        const BlendState& blendState,
        const DepthStencilState& depthStencilState,
        const RasterizerState& rasterizerState
    );
};

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
