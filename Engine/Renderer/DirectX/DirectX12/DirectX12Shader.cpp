#include "DirectX12Shader.h"
#include "DirectX12RenderAPI.h"
#include <d3dcompiler.h>
#include <fstream>
#include <stdexcept>
#include <iostream>

#pragma comment(lib, "d3dcompiler.lib")

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DirectX12Shader::DirectX12Shader(DirectX12RenderAPI* api, const ShaderDesc& desc)
    : m_api(api)
    , m_desc(desc)
{
    m_bytecode = {};
    CompileShader();
}

DirectX12Shader::~DirectX12Shader() {
}

bool DirectX12Shader::CompileShader() {
    const char* target = nullptr;
    switch (m_desc.stage) {
        case ShaderStage::Vertex: target = "vs_5_1"; break;
        case ShaderStage::Fragment: target = "ps_5_1"; break;
        case ShaderStage::Compute: target = "cs_5_1"; break;
        case ShaderStage::Geometry: target = "gs_5_1"; break;
        default: return false;
    }
    
    ComPtr<ID3DBlob> blob;
    ComPtr<ID3DBlob> errorBlob;
    
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif
    
    // 构建预处理器定义
    std::vector<D3D_SHADER_MACRO> defines;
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
        blob.GetAddressOf(),
        errorBlob.GetAddressOf()
    );
    
    if (FAILED(hr)) {
        if (errorBlob) {
            ::std::cerr << "Shader compilation error:\n" << static_cast<const char*>(errorBlob->GetBufferPointer()) << ::std::endl;
        }
        return false;
    }
    
    m_shaderData.resize(blob->GetBufferSize());
    memcpy(m_shaderData.data(), blob->GetBufferPointer(), blob->GetBufferSize());
    
    m_bytecode.pShaderBytecode = m_shaderData.data();
    m_bytecode.BytecodeLength = m_shaderData.size();
    
    return true;
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
