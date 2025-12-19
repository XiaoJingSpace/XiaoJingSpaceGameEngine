#include "OpenGLShader.h"
#include <sstream>
#include <iostream>

namespace Engine {
namespace Renderer {
namespace OpenGL {

OpenGLShader::OpenGLShader(const ShaderDesc& desc)
    : m_desc(desc)
    , m_handle(0)
    , m_valid(false)
{
    m_valid = CompileShader();
}

OpenGLShader::~OpenGLShader() {
    DestroyShader();
}

std::string OpenGLShader::PreprocessShader(const std::string& source) const {
    std::ostringstream oss;
    
    // 添加版本指令
    oss << "#version 430 core\n";
    
    // 添加预处理器定义
    for (const auto& define : m_desc.defines) {
        oss << "#define " << define << "\n";
    }
    
    // 添加原始源码
    oss << source;
    
    return oss.str();
}

bool OpenGLShader::CompileShader() {
    // 创建 Shader
    GLenum shaderType = ToGLShaderType(m_desc.stage);
    m_handle = glCreateShader(shaderType);
    
    if (m_handle == 0) {
        std::cerr << "Failed to create OpenGL shader" << std::endl;
        return false;
    }
    
    // 预处理 Shader 源码
    std::string processedSource = PreprocessShader(m_desc.source);
    const char* sourcePtr = processedSource.c_str();
    
    // 编译 Shader
    glShaderSource(m_handle, 1, &sourcePtr, nullptr);
    glCompileShader(m_handle);
    
    // 检查编译状态
    GLint compileStatus = 0;
    glGetShaderiv(m_handle, GL_COMPILE_STATUS, &compileStatus);
    
    if (compileStatus == GL_FALSE) {
        GLint logLength = 0;
        glGetShaderiv(m_handle, GL_INFO_LOG_LENGTH, &logLength);
        
        if (logLength > 0) {
            std::vector<char> log(logLength);
            glGetShaderInfoLog(m_handle, logLength, nullptr, log.data());
            std::cerr << "Shader compilation failed:\n" << log.data() << std::endl;
        }
        
        glDeleteShader(m_handle);
        m_handle = 0;
        return false;
    }
    
    return true;
}

void OpenGLShader::DestroyShader() {
    if (m_handle != 0) {
        glDeleteShader(m_handle);
        m_handle = 0;
    }
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
