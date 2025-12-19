#pragma once

#include "../RenderAPI.h"
#include "OpenGLUtils.h"

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL 纹理实现
 */
class OpenGLTexture : public ITexture {
public:
    OpenGLTexture(const TextureDesc& desc);
    ~OpenGLTexture() override;

    // ITexture interface
    const TextureDesc& GetDesc() const override { return m_desc; }
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(static_cast<uintptr_t>(m_handle)); }
    
    bool UpdateData(const void* data, uint32_t mipLevel = 0, uint32_t arrayLayer = 0) override;
    bool UpdateSubData(const void* data, uint32_t x, uint32_t y, uint32_t z,
                       uint32_t width, uint32_t height, uint32_t depth,
                       uint32_t mipLevel = 0, uint32_t arrayLayer = 0) override;
    
    bool GenerateMipmaps() override;

    // OpenGL specific
    GLuint GetHandle() const { return m_handle; }

private:
    TextureDesc m_desc;
    GLuint m_handle;
    GLenum m_target;
    
    void CreateTexture();
    void DestroyTexture();
};

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
