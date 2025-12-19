#include "DirectX11Shader.h"
#include "DirectX11RenderAPI.h"
#include <d3dcompiler.h>
#include <stdexcept>
#include <iostream>

#pragma comment(lib, "d3dcompiler.lib")

namespace Engine {
namespace Renderer {
namespace DirectX11 {

DirectX11Shader::DirectX11Shader(DirectX11RenderAPI* api, const ShaderDesc& desc)
    : m_api(api)
    , m_desc(desc)
{
    CompileShader();
}

DirectX11Shader::~DirectX11Shader() {
}

bool DirectX11Shader::CompileShader() {
    const char* target = nullptr;
    switch (m_desc.stage) {
        case ShaderStage::Vertex: target = "vs_5_0"; break;
        case ShaderStage::Fragment: target = "ps_5_0"; break;
        case ShaderStage::Compute: target = "cs_5_0"; break;
        case ShaderStage::Geometry: target = "gs_5_0"; break;
        default: return false;
    }
    
    ComPtr<ID3DBlob> errorBlob;
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif
    
    // 构建预处理器定义
    ::std::vector<D3D_SHADER_MACRO> defines;
    for (const auto& define : m_desc.defines) {
        D3D_SHADER_MACRO macro = {};
        macro.Name = define.c_str();
        macro.Definition = "1";
        defines.push_back(macro);
    }
    D3D_SHADER_MACRO nullMacro = { nullptr, nullptr };
    defines.push_back(nullMacro);
    
    HRESULT hr = D3DCompile(
        m_desc.source.c_str(),
        m_desc.source.length(),
        nullptr,
        defines.data(),
        nullptr,
        m_desc.entryPoint.c_str(),
        target,
        flags,
        0,
        m_blob.GetAddressOf(),
        errorBlob.GetAddressOf()
    );
    
    if (FAILED(hr)) {
        if (errorBlob) {
            ::std::cerr << "Shader compilation error:\n" << static_cast<const char*>(errorBlob->GetBufferPointer()) << ::std::endl;
        }
        return false;
    }
    
    // 创建 Shader 对象
    switch (m_desc.stage) {
        case ShaderStage::Vertex:
            hr = m_api->GetDevice()->CreateVertexShader(m_blob->GetBufferPointer(), m_blob->GetBufferSize(), nullptr, m_vertexShader.GetAddressOf());
            break;
        case ShaderStage::Fragment:
            hr = m_api->GetDevice()->CreatePixelShader(m_blob->GetBufferPointer(), m_blob->GetBufferSize(), nullptr, m_pixelShader.GetAddressOf());
            break;
        case ShaderStage::Compute:
            hr = m_api->GetDevice()->CreateComputeShader(m_blob->GetBufferPointer(), m_blob->GetBufferSize(), nullptr, m_computeShader.GetAddressOf());
            break;
        default:
            return false;
    }
    
    return SUCCEEDED(hr);
}

void* DirectX11Shader::GetNativeHandle() const {
    switch (m_desc.stage) {
        case ShaderStage::Vertex: return m_vertexShader.Get();
        case ShaderStage::Fragment: return m_pixelShader.Get();
        case ShaderStage::Compute: return m_computeShader.Get();
        default: return nullptr;
    }
}

bool DirectX11Shader::IsValid() const {
    return m_vertexShader || m_pixelShader || m_computeShader;
}

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
