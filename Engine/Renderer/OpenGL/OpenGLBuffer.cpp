#include "OpenGLBuffer.h"
#include <cstring>

namespace Engine {
namespace Renderer {
namespace OpenGL {

OpenGLBuffer::OpenGLBuffer(const BufferDesc& desc)
    : m_desc(desc)
    , m_handle(0)
    , m_target(ToGLBufferTarget(desc.type))
    , m_mapped(false)
{
    CreateBuffer();
}

OpenGLBuffer::~OpenGLBuffer() {
    if (m_mapped) {
        Unmap();
    }
    DestroyBuffer();
}

void OpenGLBuffer::CreateBuffer() {
    glGenBuffers(1, &m_handle);
    GL_CHECK_ERROR();
    
    glBindBuffer(m_target, m_handle);
    GL_CHECK_ERROR();
    
    GLenum usage = ToGLBufferUsage(m_desc.usage);
    glBufferData(m_target, m_desc.size, m_desc.initialData, usage);
    GL_CHECK_ERROR();
    
    glBindBuffer(m_target, 0);
    GL_CHECK_ERROR();
}

void OpenGLBuffer::DestroyBuffer() {
    if (m_handle != 0) {
        glDeleteBuffers(1, &m_handle);
        m_handle = 0;
    }
}

bool OpenGLBuffer::UpdateData(const void* data, size_t offset, size_t size) {
    if (!data) return false;
    
    size_t updateSize = (size == 0) ? m_desc.size - offset : size;
    if (offset + updateSize > m_desc.size) return false;
    
    glBindBuffer(m_target, m_handle);
    GL_CHECK_ERROR();
    
    uint32_t usageFlags = static_cast<uint32_t>(m_desc.usage);
    if (usageFlags & static_cast<uint32_t>(BufferUsage::Dynamic)) {
        glBufferSubData(m_target, offset, updateSize, data);
    } else {
        // 对于静态缓冲区，需要重新分配
        GLenum usage = ToGLBufferUsage(m_desc.usage);
        glBufferData(m_target, m_desc.size, nullptr, usage);
        glBufferSubData(m_target, offset, updateSize, data);
    }
    
    glBindBuffer(m_target, 0);
    return !GL_CHECK_ERROR();
}

void* OpenGLBuffer::Map(BufferUsage usage) {
    if (m_mapped) return nullptr;
    
    uint32_t usageFlags = static_cast<uint32_t>(m_desc.usage);
    if (!(usageFlags & static_cast<uint32_t>(BufferUsage::Mapped))) {
        return nullptr; // 缓冲区不支持映射
    }
    
    glBindBuffer(m_target, m_handle);
    GL_CHECK_ERROR();
    
    GLenum access = GL_MAP_WRITE_BIT;
    uint32_t mapUsageFlags = static_cast<uint32_t>(usage);
    if (mapUsageFlags & static_cast<uint32_t>(BufferUsage::Dynamic)) {
        access |= GL_MAP_INVALIDATE_BUFFER_BIT;
    }
    
    void* ptr = glMapBuffer(m_target, access);
    if (ptr) {
        m_mapped = true;
    }
    
    glBindBuffer(m_target, 0);
    return ptr;
}

void OpenGLBuffer::Unmap() {
    if (!m_mapped) return;
    
    glBindBuffer(m_target, m_handle);
    glUnmapBuffer(m_target);
    GL_CHECK_ERROR();
    glBindBuffer(m_target, 0);
    
    m_mapped = false;
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
