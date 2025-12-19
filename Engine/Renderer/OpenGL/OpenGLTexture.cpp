#include "OpenGLTexture.h"
#include <cstring>

namespace Engine {
namespace Renderer {
namespace OpenGL {

OpenGLTexture::OpenGLTexture(const TextureDesc& desc)
    : m_desc(desc)
    , m_handle(0)
    , m_target(ToGLTextureTarget(desc.type))
{
    CreateTexture();
}

OpenGLTexture::~OpenGLTexture() {
    DestroyTexture();
}

void OpenGLTexture::CreateTexture() {
    glGenTextures(1, &m_handle);
    GL_CHECK_ERROR();
    
    glBindTexture(m_target, m_handle);
    GL_CHECK_ERROR();
    
    GLenum internalFormat = ToGLInternalFormat(m_desc.format);
    GLenum format = ToGLFormat(m_desc.format);
    GLenum dataType = ToGLDataType(m_desc.format);
    
    // 设置纹理参数
    glTexParameteri(m_target, GL_TEXTURE_MIN_FILTER, 
                    m_desc.mipLevels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(m_target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(m_target, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(m_target, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    // 根据纹理类型创建
    switch (m_desc.type) {
        case TextureType::Texture2D: {
            for (uint32_t mip = 0; mip < m_desc.mipLevels; ++mip) {
                uint32_t mipWidth = m_desc.width >> mip;
                uint32_t mipHeight = m_desc.height >> mip;
                if (mipWidth == 0) mipWidth = 1;
                if (mipHeight == 0) mipHeight = 1;
                
                glTexImage2D(GL_TEXTURE_2D, mip, internalFormat,
                            mipWidth, mipHeight, 0, format, dataType, nullptr);
            }
            break;
        }
        case TextureType::Texture3D: {
            for (uint32_t mip = 0; mip < m_desc.mipLevels; ++mip) {
                uint32_t mipWidth = m_desc.width >> mip;
                uint32_t mipHeight = m_desc.height >> mip;
                uint32_t mipDepth = m_desc.depth >> mip;
                if (mipWidth == 0) mipWidth = 1;
                if (mipHeight == 0) mipHeight = 1;
                if (mipDepth == 0) mipDepth = 1;
                
                glTexImage3D(GL_TEXTURE_3D, mip, internalFormat,
                            mipWidth, mipHeight, mipDepth, 0, format, dataType, nullptr);
            }
            break;
        }
        case TextureType::TextureCube: {
            for (uint32_t face = 0; face < 6; ++face) {
                for (uint32_t mip = 0; mip < m_desc.mipLevels; ++mip) {
                    uint32_t mipWidth = m_desc.width >> mip;
                    uint32_t mipHeight = m_desc.height >> mip;
                    if (mipWidth == 0) mipWidth = 1;
                    if (mipHeight == 0) mipHeight = 1;
                    
                    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, mip, internalFormat,
                                mipWidth, mipHeight, 0, format, dataType, nullptr);
                }
            }
            break;
        }
        case TextureType::Texture2DArray: {
            for (uint32_t mip = 0; mip < m_desc.mipLevels; ++mip) {
                uint32_t mipWidth = m_desc.width >> mip;
                uint32_t mipHeight = m_desc.height >> mip;
                if (mipWidth == 0) mipWidth = 1;
                if (mipHeight == 0) mipHeight = 1;
                
                glTexImage3D(GL_TEXTURE_2D_ARRAY, mip, internalFormat,
                            mipWidth, mipHeight, m_desc.arrayLayers, 0, format, dataType, nullptr);
            }
            break;
        }
    }
    
    glBindTexture(m_target, 0);
    GL_CHECK_ERROR();
}

void OpenGLTexture::DestroyTexture() {
    if (m_handle != 0) {
        glDeleteTextures(1, &m_handle);
        m_handle = 0;
    }
}

bool OpenGLTexture::UpdateData(const void* data, uint32_t mipLevel, uint32_t arrayLayer) {
    if (!data) return false;
    
    glBindTexture(m_target, m_handle);
    GL_CHECK_ERROR();
    
    GLenum format = ToGLFormat(m_desc.format);
    GLenum dataType = ToGLDataType(m_desc.format);
    GLenum internalFormat = ToGLInternalFormat(m_desc.format);
    
    uint32_t mipWidth = m_desc.width >> mipLevel;
    uint32_t mipHeight = m_desc.height >> mipLevel;
    uint32_t mipDepth = m_desc.depth >> mipLevel;
    if (mipWidth == 0) mipWidth = 1;
    if (mipHeight == 0) mipHeight = 1;
    if (mipDepth == 0) mipDepth = 1;
    
    switch (m_desc.type) {
        case TextureType::Texture2D:
            glTexImage2D(GL_TEXTURE_2D, mipLevel, internalFormat,
                        mipWidth, mipHeight, 0, format, dataType, data);
            break;
        case TextureType::Texture3D:
            glTexImage3D(GL_TEXTURE_3D, mipLevel, internalFormat,
                        mipWidth, mipHeight, mipDepth, 0, format, dataType, data);
            break;
        case TextureType::TextureCube:
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + arrayLayer, mipLevel, internalFormat,
                        mipWidth, mipHeight, 0, format, dataType, data);
            break;
        case TextureType::Texture2DArray:
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, mipLevel, 0, 0, arrayLayer,
                           mipWidth, mipHeight, 1, format, dataType, data);
            break;
    }
    
    glBindTexture(m_target, 0);
    return !GL_CHECK_ERROR();
}

bool OpenGLTexture::UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                                  uint32_t width, uint32_t height, uint32_t depth,
                                  uint32_t mipLevel, uint32_t arrayLayer) {
    if (!data) return false;
    
    glBindTexture(m_target, m_handle);
    GL_CHECK_ERROR();
    
    GLenum format = ToGLFormat(m_desc.format);
    GLenum dataType = ToGLDataType(m_desc.format);
    
    switch (m_desc.type) {
        case TextureType::Texture2D:
            glTexSubImage2D(GL_TEXTURE_2D, mipLevel, x, y, width, height, format, dataType, data);
            break;
        case TextureType::Texture3D:
            glTexSubImage3D(GL_TEXTURE_3D, mipLevel, x, y, z, width, height, depth, format, dataType, data);
            break;
        case TextureType::TextureCube:
            glTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + arrayLayer, mipLevel, x, y, width, height, format, dataType, data);
            break;
        case TextureType::Texture2DArray:
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, mipLevel, x, y, arrayLayer, width, height, 1, format, dataType, data);
            break;
    }
    
    glBindTexture(m_target, 0);
    return !GL_CHECK_ERROR();
}

bool OpenGLTexture::GenerateMipmaps() {
    if (m_desc.mipLevels <= 1) return false;
    
    glBindTexture(m_target, m_handle);
    glGenerateMipmap(m_target);
    glBindTexture(m_target, 0);
    
    return !GL_CHECK_ERROR();
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
