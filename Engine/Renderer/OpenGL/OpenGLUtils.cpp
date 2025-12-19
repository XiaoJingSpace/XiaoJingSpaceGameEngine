#include "OpenGLUtils.h"
#include <iostream>

namespace Engine {
namespace Renderer {
namespace OpenGL {

// ============================================================================
// 格式转换实现
// ============================================================================

GLenum ToGLInternalFormat(TextureFormat format) {
    switch (format) {
        case TextureFormat::R8_UNORM: return GL_R8;
        case TextureFormat::R8_SNORM: return GL_R8_SNORM;
        case TextureFormat::R8_UINT: return GL_R8UI;
        case TextureFormat::R8_SINT: return GL_R8I;
        
        case TextureFormat::RG8_UNORM: return GL_RG8;
        case TextureFormat::RG8_SNORM: return GL_RG8_SNORM;
        case TextureFormat::RG16_UNORM: return GL_RG16;
        case TextureFormat::RG16_SNORM: return GL_RG16_SNORM;
        case TextureFormat::RG16_FLOAT: return GL_RG16F;
        
        case TextureFormat::RGB8_UNORM: return GL_RGB8;
        case TextureFormat::RGB8_SRGB: return GL_SRGB8;
        case TextureFormat::RGBA8_UNORM: return GL_RGBA8;
        case TextureFormat::RGBA8_SRGB: return GL_SRGB8_ALPHA8;
        case TextureFormat::RGBA16_FLOAT: return GL_RGBA16F;
        case TextureFormat::RG32_FLOAT: return GL_RG32F;
        case TextureFormat::RGBA32_FLOAT: return GL_RGBA32F;
        
        case TextureFormat::D16_UNORM: return GL_DEPTH_COMPONENT16;
        case TextureFormat::D24_UNORM_S8_UINT: return GL_DEPTH24_STENCIL8;
        case TextureFormat::D32_FLOAT: return GL_DEPTH_COMPONENT32F;
        case TextureFormat::D32_FLOAT_S8_UINT: return GL_DEPTH32F_STENCIL8;
        
        // 压缩格式
        case TextureFormat::BC1_UNORM: return GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
        case TextureFormat::BC1_SRGB: return GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT1_EXT;
        case TextureFormat::BC2_UNORM: return GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
        case TextureFormat::BC2_SRGB: return GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT;
        case TextureFormat::BC3_UNORM: return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
        case TextureFormat::BC3_SRGB: return GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT;
        case TextureFormat::BC4_UNORM: return GL_COMPRESSED_RED_RGTC1;
        case TextureFormat::BC5_UNORM: return GL_COMPRESSED_RG_RGTC2;
        case TextureFormat::BC7_UNORM: return GL_COMPRESSED_RGBA_BPTC_UNORM;
        case TextureFormat::BC7_SRGB: return GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM;
        
        default: return GL_RGBA8;
    }
}

GLenum ToGLFormat(TextureFormat format) {
    switch (format) {
        case TextureFormat::R8_UNORM:
        case TextureFormat::R8_SNORM:
        case TextureFormat::R8_UINT:
        case TextureFormat::R8_SINT:
            return GL_RED;
            
        case TextureFormat::RG8_UNORM:
        case TextureFormat::RG8_SNORM:
        case TextureFormat::RG16_UNORM:
        case TextureFormat::RG16_SNORM:
        case TextureFormat::RG16_FLOAT:
        case TextureFormat::RG32_FLOAT:
            return GL_RG;
            
        case TextureFormat::RGB8_UNORM:
        case TextureFormat::RGB8_SRGB:
            return GL_RGB;
            
        case TextureFormat::RGBA8_UNORM:
        case TextureFormat::RGBA8_SRGB:
        case TextureFormat::RGBA16_FLOAT:
        case TextureFormat::RGBA32_FLOAT:
            return GL_RGBA;
            
        case TextureFormat::D16_UNORM:
        case TextureFormat::D32_FLOAT:
            return GL_DEPTH_COMPONENT;
            
        case TextureFormat::D24_UNORM_S8_UINT:
        case TextureFormat::D32_FLOAT_S8_UINT:
            return GL_DEPTH_STENCIL;
            
        default: return GL_RGBA;
    }
}

GLenum ToGLDataType(TextureFormat format) {
    switch (format) {
        case TextureFormat::R8_UNORM:
        case TextureFormat::RG8_UNORM:
        case TextureFormat::RGB8_UNORM:
        case TextureFormat::RGBA8_UNORM:
        case TextureFormat::RGB8_SRGB:
        case TextureFormat::RGBA8_SRGB:
            return GL_UNSIGNED_BYTE;
            
        case TextureFormat::R8_SNORM:
        case TextureFormat::RG8_SNORM:
            return GL_BYTE;
            
        case TextureFormat::R8_UINT:
            return GL_UNSIGNED_BYTE;
        case TextureFormat::R8_SINT:
            return GL_BYTE;
            
        case TextureFormat::RG16_UNORM:
        case TextureFormat::RG16_SNORM:
            return GL_UNSIGNED_SHORT;
            
        case TextureFormat::RG16_FLOAT:
            return GL_HALF_FLOAT;
        case TextureFormat::RG32_FLOAT:
            return GL_FLOAT;
            
        case TextureFormat::RGBA16_FLOAT:
            return GL_HALF_FLOAT;
        case TextureFormat::RGBA32_FLOAT:
            return GL_FLOAT;
            
        case TextureFormat::D16_UNORM:
            return GL_UNSIGNED_SHORT;
        case TextureFormat::D24_UNORM_S8_UINT:
            return GL_UNSIGNED_INT_24_8;
        case TextureFormat::D32_FLOAT:
            return GL_FLOAT;
        case TextureFormat::D32_FLOAT_S8_UINT:
            return GL_FLOAT_32_UNSIGNED_INT_24_8_REV;
            
        default: return GL_UNSIGNED_BYTE;
    }
}

GLenum ToGLTextureTarget(TextureType type) {
    switch (type) {
        case TextureType::Texture2D: return GL_TEXTURE_2D;
        case TextureType::Texture3D: return GL_TEXTURE_3D;
        case TextureType::TextureCube: return GL_TEXTURE_CUBE_MAP;
        case TextureType::Texture2DArray: return GL_TEXTURE_2D_ARRAY;
        default: return GL_TEXTURE_2D;
    }
}

GLenum ToGLBufferTarget(BufferType type) {
    switch (type) {
        case BufferType::Vertex: return GL_ARRAY_BUFFER;
        case BufferType::Index: return GL_ELEMENT_ARRAY_BUFFER;
        case BufferType::Uniform: return GL_UNIFORM_BUFFER;
        case BufferType::Storage: return GL_SHADER_STORAGE_BUFFER;
        case BufferType::Indirect: return GL_DRAW_INDIRECT_BUFFER;
        default: return GL_ARRAY_BUFFER;
    }
}

GLenum ToGLBufferUsage(BufferUsage usage) {
    uint32_t usageFlags = static_cast<uint32_t>(usage);
    if (usageFlags & static_cast<uint32_t>(BufferUsage::Stream)) {
        return GL_STREAM_DRAW;
    } else if (usageFlags & static_cast<uint32_t>(BufferUsage::Dynamic)) {
        return GL_DYNAMIC_DRAW;
    } else {
        return GL_STATIC_DRAW;
    }
}

GLenum ToGLShaderType(ShaderStage stage) {
    switch (stage) {
        case ShaderStage::Vertex: return GL_VERTEX_SHADER;
        case ShaderStage::Fragment: return GL_FRAGMENT_SHADER;
        case ShaderStage::Geometry: return GL_GEOMETRY_SHADER;
        case ShaderStage::Compute: return GL_COMPUTE_SHADER;
        case ShaderStage::TessellationControl: return GL_TESS_CONTROL_SHADER;
        case ShaderStage::TessellationEvaluation: return GL_TESS_EVALUATION_SHADER;
        default: return GL_VERTEX_SHADER;
    }
}

GLenum ToGLCompareFunc(CompareOp op) {
    switch (op) {
        case CompareOp::Never: return GL_NEVER;
        case CompareOp::Less: return GL_LESS;
        case CompareOp::Equal: return GL_EQUAL;
        case CompareOp::LessOrEqual: return GL_LEQUAL;
        case CompareOp::Greater: return GL_GREATER;
        case CompareOp::NotEqual: return GL_NOTEQUAL;
        case CompareOp::GreaterOrEqual: return GL_GEQUAL;
        case CompareOp::Always: return GL_ALWAYS;
        default: return GL_LESS;
    }
}

GLenum ToGLBlendFactor(BlendFactor factor) {
    switch (factor) {
        case BlendFactor::Zero: return GL_ZERO;
        case BlendFactor::One: return GL_ONE;
        case BlendFactor::SrcColor: return GL_SRC_COLOR;
        case BlendFactor::OneMinusSrcColor: return GL_ONE_MINUS_SRC_COLOR;
        case BlendFactor::DstColor: return GL_DST_COLOR;
        case BlendFactor::OneMinusDstColor: return GL_ONE_MINUS_DST_COLOR;
        case BlendFactor::SrcAlpha: return GL_SRC_ALPHA;
        case BlendFactor::OneMinusSrcAlpha: return GL_ONE_MINUS_SRC_ALPHA;
        case BlendFactor::DstAlpha: return GL_DST_ALPHA;
        case BlendFactor::OneMinusDstAlpha: return GL_ONE_MINUS_DST_ALPHA;
        default: return GL_ONE;
    }
}

GLenum ToGLBlendOp(BlendOp op) {
    switch (op) {
        case BlendOp::Add: return GL_FUNC_ADD;
        case BlendOp::Subtract: return GL_FUNC_SUBTRACT;
        case BlendOp::ReverseSubtract: return GL_FUNC_REVERSE_SUBTRACT;
        case BlendOp::Min: return GL_MIN;
        case BlendOp::Max: return GL_MAX;
        default: return GL_FUNC_ADD;
    }
}

GLenum ToGLCullFace(CullMode mode) {
    switch (mode) {
        case CullMode::None: return GL_NONE;
        case CullMode::Front: return GL_FRONT;
        case CullMode::Back: return GL_BACK;
        case CullMode::FrontAndBack: return GL_FRONT_AND_BACK;
        default: return GL_BACK;
    }
}

GLenum ToGLPolygonMode(PolygonMode mode) {
    switch (mode) {
        case PolygonMode::Fill: return GL_FILL;
        case PolygonMode::Line: return GL_LINE;
        case PolygonMode::Point: return GL_POINT;
        default: return GL_FILL;
    }
}

GLenum ToGLFilterMode(FilterMode mode) {
    switch (mode) {
        case FilterMode::Nearest: return GL_NEAREST;
        case FilterMode::Linear: return GL_LINEAR;
        default: return GL_LINEAR;
    }
}

GLenum ToGLWrapMode(WrapMode mode) {
    switch (mode) {
        case WrapMode::Repeat: return GL_REPEAT;
        case WrapMode::ClampToEdge: return GL_CLAMP_TO_EDGE;
        case WrapMode::ClampToBorder: return GL_CLAMP_TO_BORDER;
        case WrapMode::MirroredRepeat: return GL_MIRRORED_REPEAT;
        default: return GL_REPEAT;
    }
}

GLenum ToGLPrimitiveType(PrimitiveType type) {
    switch (type) {
        case PrimitiveType::Points: return GL_POINTS;
        case PrimitiveType::Lines: return GL_LINES;
        case PrimitiveType::LineStrip: return GL_LINE_STRIP;
        case PrimitiveType::Triangles: return GL_TRIANGLES;
        case PrimitiveType::TriangleStrip: return GL_TRIANGLE_STRIP;
        case PrimitiveType::TriangleFan: return GL_TRIANGLE_FAN;
        default: return GL_TRIANGLES;
    }
}

// ============================================================================
// 错误检查
// ============================================================================

bool CheckGLError(const char* file, int line) {
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        const char* errorString = nullptr;
        switch (error) {
            case GL_INVALID_ENUM: errorString = "GL_INVALID_ENUM"; break;
            case GL_INVALID_VALUE: errorString = "GL_INVALID_VALUE"; break;
            case GL_INVALID_OPERATION: errorString = "GL_INVALID_OPERATION"; break;
            case GL_OUT_OF_MEMORY: errorString = "GL_OUT_OF_MEMORY"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: errorString = "GL_INVALID_FRAMEBUFFER_OPERATION"; break;
            default: errorString = "Unknown GL Error"; break;
        }
        std::cerr << "OpenGL Error [" << file << ":" << line << "] " << errorString << " (0x" << std::hex << error << ")" << std::endl;
        return true;
    }
    return false;
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
