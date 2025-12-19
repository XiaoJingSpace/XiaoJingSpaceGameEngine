#include "OpenGLRenderTarget.h"
#include <iostream>
#include <iomanip>

namespace Engine {
namespace Renderer {
namespace OpenGL {

OpenGLRenderTarget::OpenGLRenderTarget(const RenderTargetDesc& desc)
    : m_desc(desc)
    , m_framebuffer(0)
{
    CreateFramebuffer();
}

OpenGLRenderTarget::~OpenGLRenderTarget() {
    DestroyFramebuffer();
}

void OpenGLRenderTarget::CreateFramebuffer() {
    // 创建 Framebuffer
    glGenFramebuffers(1, &m_framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    GL_CHECK_ERROR();
    
    // 创建颜色纹理
    m_colorTextures.resize(m_desc.colorBufferCount);
    std::vector<GLenum> drawBuffers;
    
    for (uint32_t i = 0; i < m_desc.colorBufferCount; ++i) {
        TextureDesc colorDesc;
        colorDesc.type = TextureType::Texture2D;
        colorDesc.format = m_desc.colorFormat;
        colorDesc.width = m_desc.width;
        colorDesc.height = m_desc.height;
        colorDesc.mipLevels = 1;
        colorDesc.usage = TextureUsage::RenderTarget | TextureUsage::Sampled;
        
        m_colorTextures[i] = std::make_unique<OpenGLTexture>(colorDesc);
        GLuint colorTexture = m_colorTextures[i]->GetHandle();
        
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, colorTexture, 0);
        drawBuffers.push_back(GL_COLOR_ATTACHMENT0 + i);
    }
    
    // 设置绘制缓冲区
    if (!drawBuffers.empty()) {
        glDrawBuffers(static_cast<GLsizei>(drawBuffers.size()), drawBuffers.data());
    }
    
    // 创建深度模板纹理
    if (m_desc.hasDepthStencil) {
        TextureDesc depthDesc;
        depthDesc.type = TextureType::Texture2D;
        depthDesc.format = m_desc.depthFormat;
        depthDesc.width = m_desc.width;
        depthDesc.height = m_desc.height;
        depthDesc.mipLevels = 1;
        depthDesc.usage = TextureUsage::DepthStencil | TextureUsage::Sampled;
        
        m_depthTexture = std::make_unique<OpenGLTexture>(depthDesc);
        GLuint depthTexture = m_depthTexture->GetHandle();
        
        GLenum attachment = (m_desc.depthFormat == TextureFormat::D24_UNORM_S8_UINT || 
                            m_desc.depthFormat == TextureFormat::D32_FLOAT_S8_UINT) ?
                            GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT;
        
        glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, depthTexture, 0);
    }
    
    // 检查 Framebuffer 完整性
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer incomplete: 0x" << std::hex << status << std::endl;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    GL_CHECK_ERROR();
}

void OpenGLRenderTarget::DestroyFramebuffer() {
    if (m_framebuffer != 0) {
        glDeleteFramebuffers(1, &m_framebuffer);
        m_framebuffer = 0;
    }
    m_colorTextures.clear();
    m_depthTexture.reset();
}

ITexture* OpenGLRenderTarget::GetColorTexture(uint32_t index) {
    if (index >= m_colorTextures.size()) return nullptr;
    return m_colorTextures[index].get();
}

ITexture* OpenGLRenderTarget::GetDepthTexture() {
    return m_depthTexture.get();
}

void OpenGLRenderTarget::Bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
}

void OpenGLRenderTarget::Unbind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
