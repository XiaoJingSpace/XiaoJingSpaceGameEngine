#include "ShaderAsset.h"
#include "ShaderLabParser.h"
#include "ShaderCompiler.h"
#include "../Application/Application.h"
#include "../Core/Log.h"
#include <algorithm>

namespace Engine {
namespace Asset {

ShaderAsset::ShaderAsset() {
}

ShaderAsset::~ShaderAsset() {
}

bool ShaderAsset::Compile(const std::string& shaderLabSource) {
    m_shaderLabSource = shaderLabSource;

    // Parse ShaderLab source
    auto parseResult = ShaderLabParser::Parse(shaderLabSource);
    if (!parseResult.success) {
        return false;
    }

    // Copy parsed data
    m_properties = parseResult.shader.m_properties;
    m_subShaders = parseResult.shader.m_subShaders;

    return true;
}

ShaderAsset::Pass* ShaderAsset::FindPass(const std::string& passName) {
    for (auto& subShader : m_subShaders) {
        for (auto& pass : subShader.passes) {
            if (pass.name == passName) {
                return &pass;
            }
        }
    }
    return nullptr;
}

const ShaderAsset::Pass* ShaderAsset::FindPass(const std::string& passName) const {
    for (const auto& subShader : m_subShaders) {
        for (const auto& pass : subShader.passes) {
            if (pass.name == passName) {
                return &pass;
            }
        }
    }
    return nullptr;
}

ShaderAsset::Pass* ShaderAsset::FindPassByTag(const std::string& tagKey, const std::string& tagValue) {
    for (auto& subShader : m_subShaders) {
        for (auto& pass : subShader.passes) {
            auto it = pass.tags.find(tagKey);
            if (it != pass.tags.end() && it->second == tagValue) {
                return &pass;
            }
        }
    }
    return nullptr;
}

const ShaderAsset::Pass* ShaderAsset::FindPassByTag(const std::string& tagKey, const std::string& tagValue) const {
    for (const auto& subShader : m_subShaders) {
        for (const auto& pass : subShader.passes) {
            auto it = pass.tags.find(tagKey);
            if (it != pass.tags.end() && it->second == tagValue) {
                return &pass;
            }
        }
    }
    return nullptr;
}

std::shared_ptr<Renderer::IShader> ShaderAsset::GetVariant(const std::vector<std::string>& keywords) {
    // Check cache
    auto it = m_variants.find(keywords);
    if (it != m_variants.end()) {
        return it->second;
    }

    // Compile shader variant with keywords
    if (m_subShaders.empty()) {
        return nullptr;
    }

    // Use first SubShader for now (should select based on LOD)
    const auto& subShader = m_subShaders[0];
    if (subShader.passes.empty()) {
        return nullptr;
    }

    // Use first Pass (should select based on LightMode tag)
    const auto& pass = subShader.passes[0];
    
    // Get render backend from Application
    try {
        auto& app = Application::Get();
        auto* renderAPI = app.GetRenderAPI();
        if (!renderAPI) {
            return nullptr;
        }
        
        // Get backend from render API
        Renderer::RenderBackend backend = renderAPI->GetBackend();
    
    // Compile each shader stage
    std::map<Renderer::ShaderStage, std::shared_ptr<Renderer::IShader>> compiledShaders;
    
    for (const auto& [stage, source] : pass.sourceCode) {
        ShaderCompiler::CompileOptions options;
        options.targetBackend = backend;
        options.defines = keywords;
        options.optimize = true;
        options.debug = false;
        
        ShaderCompiler::CompileResult compileResult = ShaderCompiler::Compile(source, stage, options);
        
        if (!compileResult.success) {
            Core::Log::ErrorFmt("Failed to compile shader stage %d: %s", 
                                static_cast<int>(stage), compileResult.errorMessage.c_str());
            return nullptr;
        }
        
        // Create shader from compiled result
        Renderer::ShaderDesc shaderDesc;
        shaderDesc.stage = stage;
        shaderDesc.entryPoint = "main";
        shaderDesc.defines = keywords;
        
        switch (backend) {
            case Renderer::RenderBackend::OpenGL:
                shaderDesc.source = compileResult.glslSource;
                break;
            case Renderer::RenderBackend::Vulkan:
                // Convert SPIR-V to string representation or use bytecode directly
                // For now, we'll need to store SPIR-V separately
                shaderDesc.source = source;  // Fallback to original source
                break;
            case Renderer::RenderBackend::DirectX11:
            case Renderer::RenderBackend::DirectX12:
                // HLSL bytecode needs special handling
                shaderDesc.source = source;  // Fallback to original source
                break;
            default:
                return nullptr;
        }
        
        auto shader = renderAPI->CreateShader(shaderDesc);
        if (!shader || !shader->IsValid()) {
            Core::Log::ErrorFmt("Failed to create shader for stage %d", static_cast<int>(stage));
            return nullptr;
        }
        
        // Convert unique_ptr to shared_ptr for caching
        // Note: This assumes IShader is copyable/movable, which it should be
        compiledShaders[stage] = std::shared_ptr<Renderer::IShader>(shader.release());
    }
    
    // For now, return the first compiled shader
    // In a full implementation, we'd return a ShaderProgram that contains all stages
    if (!compiledShaders.empty()) {
        auto firstShader = compiledShaders.begin()->second;
        // Cache the variant
        m_variants[keywords] = firstShader;
        return firstShader;
    }
    
    return nullptr;
}

} // namespace Asset
} // namespace Engine
