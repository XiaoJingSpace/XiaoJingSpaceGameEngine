#pragma once

#include "../RenderAPI.h"
#include "OpenGLShader.h"
#include "OpenGLUtils.h"
#include <memory>

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL 管线状态实现
 */
class OpenGLPipelineState : public IPipelineState {
public:
    OpenGLPipelineState(
        OpenGLShader* vertexShader,
        OpenGLShader* fragmentShader,
        const BlendState& blendState,
        const DepthStencilState& depthStencilState,
        const RasterizerState& rasterizerState
    );
    ~OpenGLPipelineState() override;

    // IPipelineState interface
    bool IsValid() const override { return m_program != 0 && m_valid; }
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(static_cast<uintptr_t>(m_program)); }

    // OpenGL specific
    GLuint GetProgram() const { return m_program; }
    const BlendState& GetBlendState() const { return m_blendState; }
    const DepthStencilState& GetDepthStencilState() const { return m_depthStencilState; }
    const RasterizerState& GetRasterizerState() const { return m_rasterizerState; }
    
    void ApplyBlendState() const;
    void ApplyDepthStencilState() const;
    void ApplyRasterizerState() const;

private:
    GLuint m_program;
    bool m_valid;
    
    BlendState m_blendState;
    DepthStencilState m_depthStencilState;
    RasterizerState m_rasterizerState;
    
    bool LinkProgram(OpenGLShader* vertexShader, OpenGLShader* fragmentShader);
    void DestroyProgram();
};

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
