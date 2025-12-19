#include "OpenGLPipelineState.h"
#include "OpenGLUtils.h"
#include <iostream>

namespace Engine {
namespace Renderer {
namespace OpenGL {

OpenGLPipelineState::OpenGLPipelineState(
    OpenGLShader* vertexShader,
    OpenGLShader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
    : m_program(0)
    , m_valid(false)
    , m_blendState(blendState)
    , m_depthStencilState(depthStencilState)
    , m_rasterizerState(rasterizerState)
{
    m_valid = LinkProgram(vertexShader, fragmentShader);
}

OpenGLPipelineState::~OpenGLPipelineState() {
    DestroyProgram();
}

bool OpenGLPipelineState::LinkProgram(OpenGLShader* vertexShader, OpenGLShader* fragmentShader) {
    if (!vertexShader || !vertexShader->IsValid()) {
        std::cerr << "Invalid vertex shader" << std::endl;
        return false;
    }
    
    if (!fragmentShader || !fragmentShader->IsValid()) {
        std::cerr << "Invalid fragment shader" << std::endl;
        return false;
    }
    
    // 创建程序
    m_program = glCreateProgram();
    if (m_program == 0) {
        std::cerr << "Failed to create OpenGL program" << std::endl;
        return false;
    }
    
    // 附加 Shader
    glAttachShader(m_program, vertexShader->GetHandle());
    glAttachShader(m_program, fragmentShader->GetHandle());
    
    // 链接程序
    glLinkProgram(m_program);
    
    // 检查链接状态
    GLint linkStatus = 0;
    glGetProgramiv(m_program, GL_LINK_STATUS, &linkStatus);
    
    if (linkStatus == GL_FALSE) {
        GLint logLength = 0;
        glGetProgramiv(m_program, GL_INFO_LOG_LENGTH, &logLength);
        
        if (logLength > 0) {
            std::vector<char> log(logLength);
            glGetProgramInfoLog(m_program, logLength, nullptr, log.data());
            std::cerr << "Program linking failed:\n" << log.data() << std::endl;
        }
        
        glDeleteProgram(m_program);
        m_program = 0;
        return false;
    }
    
    return true;
}

void OpenGLPipelineState::DestroyProgram() {
    if (m_program != 0) {
        glDeleteProgram(m_program);
        m_program = 0;
    }
}

void OpenGLPipelineState::ApplyBlendState() const {
    if (m_blendState.enable) {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(
            ToGLBlendFactor(m_blendState.srcColor),
            ToGLBlendFactor(m_blendState.dstColor),
            ToGLBlendFactor(m_blendState.srcAlpha),
            ToGLBlendFactor(m_blendState.dstAlpha)
        );
        glBlendEquationSeparate(
            ToGLBlendOp(m_blendState.colorOp),
            ToGLBlendOp(m_blendState.alphaOp)
        );
        glColorMask(
            m_blendState.writeR,
            m_blendState.writeG,
            m_blendState.writeB,
            m_blendState.writeA
        );
    } else {
        glDisable(GL_BLEND);
    }
}

void OpenGLPipelineState::ApplyDepthStencilState() const {
    if (m_depthStencilState.depthTest) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(ToGLCompareFunc(m_depthStencilState.depthCompare));
        glDepthMask(m_depthStencilState.depthWrite);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    
    if (m_depthStencilState.stencilTest) {
        glEnable(GL_STENCIL_TEST);
        glStencilMask(m_depthStencilState.stencilWriteMask);
        glStencilFuncSeparate(
            GL_FRONT,
            ToGLCompareFunc(m_depthStencilState.stencilFrontCompare),
            0,
            m_depthStencilState.stencilReadMask
        );
        glStencilOpSeparate(
            GL_FRONT,
            m_depthStencilState.stencilFrontFail,
            m_depthStencilState.stencilFrontDepthFail,
            m_depthStencilState.stencilFrontPass
        );
        glStencilFuncSeparate(
            GL_BACK,
            ToGLCompareFunc(m_depthStencilState.stencilBackCompare),
            0,
            m_depthStencilState.stencilReadMask
        );
        glStencilOpSeparate(
            GL_BACK,
            m_depthStencilState.stencilBackFail,
            m_depthStencilState.stencilBackDepthFail,
            m_depthStencilState.stencilBackPass
        );
    } else {
        glDisable(GL_STENCIL_TEST);
    }
}

void OpenGLPipelineState::ApplyRasterizerState() const {
    if (m_rasterizerState.cullMode != CullMode::None) {
        glEnable(GL_CULL_FACE);
        glCullFace(ToGLCullFace(m_rasterizerState.cullMode));
    } else {
        glDisable(GL_CULL_FACE);
    }
    
    glFrontFace(m_rasterizerState.frontFaceCCW ? GL_CCW : GL_CW);
    glPolygonMode(GL_FRONT_AND_BACK, ToGLPolygonMode(m_rasterizerState.polygonMode));
    glLineWidth(m_rasterizerState.lineWidth);
    
    if (m_rasterizerState.depthClip) {
        glEnable(GL_DEPTH_CLAMP);
    } else {
        glDisable(GL_DEPTH_CLAMP);
    }
    
    if (m_rasterizerState.scissorTest) {
        glEnable(GL_SCISSOR_TEST);
    } else {
        glDisable(GL_SCISSOR_TEST);
    }
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
