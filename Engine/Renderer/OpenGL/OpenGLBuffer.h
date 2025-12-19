#pragma once

#include "../RenderAPI.h"
#include "OpenGLUtils.h"

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL 缓冲区实现
 */
class OpenGLBuffer : public IBuffer {
public:
    OpenGLBuffer(const BufferDesc& desc);
    ~OpenGLBuffer() override;

    // IBuffer interface
    const BufferDesc& GetDesc() const override { return m_desc; }
    size_t GetSize() const override { return m_desc.size; }
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(static_cast<uintptr_t>(m_handle)); }
    
    bool UpdateData(const void* data, size_t offset = 0, size_t size = 0) override;
    
    void* Map(BufferUsage usage) override;
    void Unmap() override;

    // OpenGL specific
    GLuint GetHandle() const { return m_handle; }
    GLenum GetTarget() const { return m_target; }

private:
    BufferDesc m_desc;
    GLuint m_handle;
    GLenum m_target;
    bool m_mapped;
    
    void CreateBuffer();
    void DestroyBuffer();
};

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
