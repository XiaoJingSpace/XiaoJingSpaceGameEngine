#pragma once

#include "../../RenderAPI.h"
#include <d3d12.h>
#include <vector>

namespace Engine {
namespace Renderer {
namespace DirectX12 {

class DirectX12RenderAPI;

/**
 * DirectX 12 Shader 实现
 */
class DirectX12Shader : public IShader {
public:
    DirectX12Shader(DirectX12RenderAPI* api, const ShaderDesc& desc);
    ~DirectX12Shader() override;

    // IShader interface
    const ShaderDesc& GetDesc() const override { return m_desc; }
    ShaderStage GetStage() const override { return m_desc.stage; }
    void* GetNativeHandle() const override { return const_cast<void*>(m_bytecode.pShaderBytecode); }
    
    bool IsValid() const override { return m_bytecode.pShaderBytecode != nullptr; }

    // DirectX 12 specific
    const D3D12_SHADER_BYTECODE& GetBytecode() const { return m_bytecode; }

private:
    DirectX12RenderAPI* m_api;
    ShaderDesc m_desc;
    D3D12_SHADER_BYTECODE m_bytecode;
    std::vector<uint8_t> m_shaderData;
    
    bool CompileShader();
};

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
