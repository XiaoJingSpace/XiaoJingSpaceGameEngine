#include "ShaderCompiler.h"
#include "../Application/Application.h"
#include "../Core/Log.h"
#include <sstream>
#include <algorithm>
#include <fstream>
#include <cstring>

#ifdef _WIN32
#include <d3dcompiler.h>
#include <wrl/client.h>  // For ComPtr
using Microsoft::WRL::ComPtr;
// Note: d3dcompiler.lib is linked via CMakeLists.txt
// #pragma comment(lib, "d3dcompiler.lib") is also present for MSVC compatibility
#pragma comment(lib, "d3dcompiler.lib")
#endif

namespace Engine {
namespace Asset {

ShaderCompiler::CompileResult ShaderCompiler::Compile(
    const std::string& source,
    Renderer::ShaderStage stage,
    const CompileOptions& options) {
    
    CompileResult result;

    // Preprocess variants
    std::string processedSource = PreprocessVariants(source, options.defines);

    // Compile based on backend
    switch (options.targetBackend) {
        case Renderer::RenderBackend::OpenGL:
            result = CompileGLSL(processedSource, stage, options);
            break;
        case Renderer::RenderBackend::Vulkan:
            result = CompileToSPIRV(processedSource, stage, options);
            break;
        case Renderer::RenderBackend::DirectX11:
        case Renderer::RenderBackend::DirectX12:
            result = CompileHLSL(processedSource, stage, options);
            break;
        default:
            result.errorMessage = "Unsupported render backend";
            break;
    }

    return result;
}

ShaderCompiler::CompileResult ShaderCompiler::CompileGLSL(
    const std::string& glslSource,
    Renderer::ShaderStage stage,
    const CompileOptions& options) {
    
    CompileResult result;

    // For OpenGL, we can use GLSL source directly
    // But we should validate it if possible
    // Note: Full validation requires OpenGL context or glslangValidator
    result.glslSource = glslSource;
    result.success = true;
    
    // Basic validation: check for #version directive
    if (glslSource.find("#version") == std::string::npos) {
        Core::Log::Warning("GLSL shader missing #version directive");
    }
    
    return result;
}

ShaderCompiler::CompileResult ShaderCompiler::CompileHLSL(
    const std::string& hlslSource,
    Renderer::ShaderStage stage,
    const CompileOptions& options) {
    
    CompileResult result;

#ifdef _WIN32
    // Determine shader target based on stage
    const char* target = nullptr;
    switch (stage) {
        case Renderer::ShaderStage::Vertex:
            target = "vs_5_1";
            break;
        case Renderer::ShaderStage::Fragment:
            target = "ps_5_1";
            break;
        case Renderer::ShaderStage::Compute:
            target = "cs_5_1";
            break;
        case Renderer::ShaderStage::Geometry:
            target = "gs_5_1";
            break;
        case Renderer::ShaderStage::TessellationControl:
            target = "hs_5_1";
            break;
        case Renderer::ShaderStage::TessellationEvaluation:
            target = "ds_5_1";
            break;
        default:
            result.errorMessage = "Unsupported shader stage for HLSL";
            return result;
    }

    // Build preprocessor defines
    std::vector<D3D_SHADER_MACRO> defines;
    for (const auto& define : options.defines) {
        D3D_SHADER_MACRO macro = {};
        macro.Name = define.c_str();
        macro.Definition = "1";
        defines.push_back(macro);
    }
    D3D_SHADER_MACRO nullMacro = { nullptr, nullptr };
    defines.push_back(nullMacro);

    // Compile flags
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
    if (options.optimize) {
        flags |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
    } else {
        flags |= D3DCOMPILE_SKIP_OPTIMIZATION;
    }
    if (options.debug) {
        flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
    }

    ComPtr<ID3DBlob> blob;
    ComPtr<ID3DBlob> errorBlob;

    HRESULT hr = D3DCompile(
        hlslSource.c_str(),
        hlslSource.length(),
        nullptr,  // Source name
        defines.data(),
        nullptr,  // Include handler
        "main",    // Entry point
        target,
        flags,
        0,
        blob.GetAddressOf(),
        errorBlob.GetAddressOf()
    );

    if (FAILED(hr)) {
        if (errorBlob) {
            result.errorMessage = static_cast<const char*>(errorBlob->GetBufferPointer());
        } else {
            result.errorMessage = "HLSL compilation failed with unknown error";
        }
        return result;
    }

    if (blob) {
        // Copy bytecode
        result.hlslBytecode.resize(blob->GetBufferSize());
        memcpy(result.hlslBytecode.data(), blob->GetBufferPointer(), blob->GetBufferSize());
        result.success = true;
    } else {
        result.errorMessage = "HLSL compilation produced no output";
    }
#else
    result.errorMessage = "HLSL compilation is only supported on Windows";
#endif

    return result;
}

ShaderCompiler::CompileResult ShaderCompiler::CompileToSPIRV(
    const std::string& glslSource,
    Renderer::ShaderStage stage,
    const CompileOptions& options) {
    
    CompileResult result;

    // Try to use shaderc if available
    result = CompileWithShaderc(glslSource, stage, options);
    if (result.success) {
        return result;
    }

    // Fallback: Try to use glslangValidator command-line tool
    // This is a workaround when shaderc library is not available
    result.errorMessage = "SPIR-V compilation requires shaderc library or glslangValidator tool";
    Core::Log::Warning("SPIR-V compilation not available. Install shaderc library or glslangValidator tool.");
    
    return result;
}

std::string ShaderCompiler::PreprocessVariants(
    const std::string& source,
    const std::vector<std::string>& keywords) {
    
    std::string result = source;

    // Add #define for each keyword
    std::stringstream defines;
    for (const auto& keyword : keywords) {
        defines << "#define " << keyword << "\n";
    }

    // Insert defines after version directive
    size_t versionPos = result.find("#version");
    if (versionPos != std::string::npos) {
        size_t newlinePos = result.find('\n', versionPos);
        if (newlinePos != std::string::npos) {
            result.insert(newlinePos + 1, defines.str());
        }
    } else {
        // No version directive, prepend defines
        result = defines.str() + result;
    }

    return result;
}

ShaderCompiler::CompileResult ShaderCompiler::CompileWithShaderc(
    const std::string& source,
    Renderer::ShaderStage stage,
    const CompileOptions& options) {
    
    CompileResult result;

#ifdef SHADERC_AVAILABLE
    // Shaderc is available - use it for SPIR-V compilation
    // Note: This requires shaderc library to be linked
    // Implementation when shaderc is integrated:
    /*
    #include <shaderc/shaderc.hpp>
    
    shaderc::Compiler compiler;
    shaderc::CompileOptions compileOptions;
    
    for (const auto& define : options.defines) {
        compileOptions.AddMacroDefinition(define, "1");
    }
    
    if (options.optimize) {
        compileOptions.SetOptimizationLevel(shaderc_optimization_level_performance);
    } else {
        compileOptions.SetOptimizationLevel(shaderc_optimization_level_zero);
    }
    
    if (options.debug) {
        compileOptions.SetGenerateDebugInfo();
    }
    
    shaderc_shader_kind kind;
    switch (stage) {
        case Renderer::ShaderStage::Vertex:
            kind = shaderc_vertex_shader;
            break;
        case Renderer::ShaderStage::Fragment:
            kind = shaderc_fragment_shader;
            break;
        case Renderer::ShaderStage::Compute:
            kind = shaderc_compute_shader;
            break;
        case Renderer::ShaderStage::Geometry:
            kind = shaderc_geometry_shader;
            break;
        case Renderer::ShaderStage::TessellationControl:
            kind = shaderc_tess_control_shader;
            break;
        case Renderer::ShaderStage::TessellationEvaluation:
            kind = shaderc_tess_evaluation_shader;
            break;
        default:
            result.errorMessage = "Unsupported shader stage for SPIR-V";
            return result;
    }
    
    shaderc::SpvCompilationResult module = compiler.CompileGlslToSpv(
        source, kind, "shader", "main", compileOptions);
    
    if (module.GetCompilationStatus() != shaderc_compilation_status_success) {
        result.errorMessage = module.GetErrorMessage();
        return result;
    }
    
    result.spirvBytecode.assign(module.cbegin(), module.cend());
    result.success = true;
    return result;
    */
    
    // Fallback when shaderc is not integrated
    result.errorMessage = "Shaderc library integrated but implementation not enabled. Uncomment shaderc code in CompileWithShaderc().";
#else
    // Shaderc not available - provide clear error message
    result.errorMessage = "Shaderc library not available. Install shaderc and enable SHADERC_AVAILABLE.";
    Core::Log::Warning("SPIR-V compilation requires shaderc library. Install via: vcpkg install shaderc");
#endif
    
    return result;
}

} // namespace Asset
} // namespace Engine
