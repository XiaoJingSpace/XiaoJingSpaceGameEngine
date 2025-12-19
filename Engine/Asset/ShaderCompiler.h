#pragma once

#include "../Renderer/RenderAPI.h"
#include <string>
#include <vector>
#include <cstdint>

namespace Engine {
namespace Asset {

/**
 * @brief Shader compiler
 * 
 * Supports:
 * - GLSL compilation (OpenGL)
 * - HLSL compilation (DirectX)
 * - SPIR-V compilation (Vulkan)
 * - Shader variant preprocessing (#ifdef KEYWORD)
 */
class ShaderCompiler {
public:
    struct CompileOptions {
        Renderer::RenderBackend targetBackend;
        std::vector<std::string> defines;  // Shader keywords
        bool optimize = true;
        bool debug = false;
    };

    struct CompileResult {
        bool success = false;
        std::string errorMessage;
        std::vector<uint32_t> spirvBytecode;  // SPIR-V
        std::string glslSource;  // GLSL
        std::vector<uint8_t> hlslBytecode;  // HLSL
    };

    // Compile shader source
    static CompileResult Compile(const std::string& source, 
                                 Renderer::ShaderStage stage,
                                 const CompileOptions& options);

    // GLSL compilation (using glslangValidator or shaderc)
    static CompileResult CompileGLSL(const std::string& glslSource,
                                     Renderer::ShaderStage stage,
                                     const CompileOptions& options);

    // HLSL compilation (using D3DCompiler)
    static CompileResult CompileHLSL(const std::string& hlslSource,
                                     Renderer::ShaderStage stage,
                                     const CompileOptions& options);

    // SPIR-V compilation (using glslang or shaderc)
    static CompileResult CompileToSPIRV(const std::string& glslSource,
                                       Renderer::ShaderStage stage,
                                       const CompileOptions& options);

    // Preprocess shader variants
    static std::string PreprocessVariants(const std::string& source,
                                         const std::vector<std::string>& keywords);

private:
    // Use shaderc library for compilation
    static CompileResult CompileWithShaderc(const std::string& source,
                                           Renderer::ShaderStage stage,
                                           const CompileOptions& options);
};

} // namespace Asset
} // namespace Engine
