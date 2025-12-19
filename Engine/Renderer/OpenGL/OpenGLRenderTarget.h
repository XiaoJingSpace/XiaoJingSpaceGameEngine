#pragma once

#include "../RenderAPI.h"
#include "OpenGLTexture.h"
#include "OpenGLUtils.h"
#include <memory>
#include <vector>

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL 渲染目标实现
 */
class OpenGLRenderTarget : public IRenderTarget {
public:
    OpenGLRenderTarget(const RenderTargetDesc& desc);
    ~OpenGLRenderTarget() override;

    // IRenderTarget interface
    const RenderTargetDesc& GetDesc() const override { return m_desc; }
    uint32_t GetWidth() const override { return m_desc.width; }
    uint32_t GetHeight() const override { return m_desc.height; }
    
    ITexture* GetColorTexture(uint32_t index = 0) override;
    ITexture* GetDepthTexture() override;
    
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(static_cast<uintptr_t>(m_framebuffer)); }

    // OpenGL specific
    GLuint GetFramebuffer() const { return m_framebuffer; }
    void Bind() const;
    void Unbind() const;

private:
    RenderTargetDesc m_desc;
    GLuint m_framebuffer;
    std::vector<std::unique_ptr<OpenGLTexture>> m_colorTextures;
    std::unique_ptr<OpenGLTexture> m_depthTexture;
    
    void CreateFramebuffer();
    void DestroyFramebuffer();
};

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
