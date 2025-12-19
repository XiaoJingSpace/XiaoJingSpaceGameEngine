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
 * DirectX 11 Shader 实现
 */
class DirectX11Shader : public IShader {
public:
    DirectX11Shader(DirectX11RenderAPI* api, const ShaderDesc& desc);
    ~DirectX11Shader() override;

    // IShader interface
    const ShaderDesc& GetDesc() const override { return m_desc; }
    ShaderStage GetStage() const override { return m_desc.stage; }
    void* GetNativeHandle() const override;
    
    bool IsValid() const override;

    // DirectX 11 specific
    ID3D11VertexShader* GetVertexShader() const { return m_vertexShader.Get(); }
    ID3D11PixelShader* GetPixelShader() const { return m_pixelShader.Get(); }
    ID3D11ComputeShader* GetComputeShader() const { return m_computeShader.Get(); }
    ID3D11InputLayout* GetInputLayout() const { return m_inputLayout.Get(); }

private:
    DirectX11RenderAPI* m_api;
    ShaderDesc m_desc;
    ComPtr<ID3D11VertexShader> m_vertexShader;
    ComPtr<ID3D11PixelShader> m_pixelShader;
    ComPtr<ID3D11ComputeShader> m_computeShader;
    ComPtr<ID3D11InputLayout> m_inputLayout;
    ComPtr<ID3DBlob> m_blob;
    
    bool CompileShader();
};

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
