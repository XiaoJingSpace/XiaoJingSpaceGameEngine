#pragma once

#include "../RenderAPI.h"

// Use GLAD or GLEW for OpenGL function loading
#ifdef GLAD_AVAILABLE
    #include <glad/gl.h>
#elif defined(GLEW_AVAILABLE)
    #include <GL/glew.h>
#else
    // Fallback to system OpenGL headers
    #ifdef _WIN32
        #ifndef WIN32_LEAN_AND_MEAN
            #define WIN32_LEAN_AND_MEAN
        #endif
        #ifndef NOMINMAX
            #define NOMINMAX
        #endif
        #include <windows.h>
        #include <GL/gl.h>
    #else
        #include <GL/gl.h>
    #endif
    // Include extension definitions for missing constants
    #include "OpenGLExtensions.h"
#endif

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL 工具函数
 * 用于格式转换、状态管理等
 */

// ============================================================================
// 格式转换
// ============================================================================

/**
 * 将 TextureFormat 转换为 OpenGL 内部格式
 */
GLenum ToGLInternalFormat(TextureFormat format);

/**
 * 将 TextureFormat 转换为 OpenGL 格式
 */
GLenum ToGLFormat(TextureFormat format);

/**
 * 将 TextureFormat 转换为 OpenGL 数据类型
 */
GLenum ToGLDataType(TextureFormat format);

/**
 * 将 TextureType 转换为 OpenGL 纹理目标
 */
GLenum ToGLTextureTarget(TextureType type);

/**
 * 将 BufferType 转换为 OpenGL 缓冲区目标
 */
GLenum ToGLBufferTarget(BufferType type);

/**
 * 将 BufferUsage 转换为 OpenGL 使用方式
 */
GLenum ToGLBufferUsage(BufferUsage usage);

/**
 * 将 ShaderStage 转换为 OpenGL Shader 类型
 */
GLenum ToGLShaderType(ShaderStage stage);

/**
 * 将 CompareOp 转换为 OpenGL 比较函数
 */
GLenum ToGLCompareFunc(CompareOp op);

/**
 * 将 BlendFactor 转换为 OpenGL 混合因子
 */
GLenum ToGLBlendFactor(BlendFactor factor);

/**
 * 将 BlendOp 转换为 OpenGL 混合操作
 */
GLenum ToGLBlendOp(BlendOp op);

/**
 * 将 CullMode 转换为 OpenGL 剔除模式
 */
GLenum ToGLCullFace(CullMode mode);

/**
 * 将 PolygonMode 转换为 OpenGL 多边形模式
 */
GLenum ToGLPolygonMode(PolygonMode mode);

/**
 * 将 FilterMode 转换为 OpenGL 过滤模式
 */
GLenum ToGLFilterMode(FilterMode mode);

/**
 * 将 WrapMode 转换为 OpenGL 环绕模式
 */
GLenum ToGLWrapMode(WrapMode mode);

/**
 * 将 PrimitiveType 转换为 OpenGL 图元类型
 */
GLenum ToGLPrimitiveType(PrimitiveType type);

// ============================================================================
// 错误检查
// ============================================================================

/**
 * 检查 OpenGL 错误
 * @return 是否有错误
 */
bool CheckGLError(const char* file, int line);

#define GL_CHECK_ERROR() CheckGLError(__FILE__, __LINE__)

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
