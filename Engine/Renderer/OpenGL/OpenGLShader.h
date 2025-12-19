#pragma once

#include "../RenderAPI.h"
#include "OpenGLUtils.h"
#include <string>

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL Shader 实现
 */
class OpenGLShader : public IShader {
public:
    OpenGLShader(const ShaderDesc& desc);
    ~OpenGLShader() override;

    // IShader interface
    const ShaderDesc& GetDesc() const override { return m_desc; }
    ShaderStage GetStage() const override { return m_desc.stage; }
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(static_cast<uintptr_t>(m_handle)); }
    
    bool IsValid() const override { return m_handle != 0 && m_valid; }

    // OpenGL specific
    GLuint GetHandle() const { return m_handle; }

private:
    ShaderDesc m_desc;
    GLuint m_handle;
    bool m_valid;
    
    bool CompileShader();
    std::string PreprocessShader(const std::string& source) const;
    void DestroyShader();
};

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
