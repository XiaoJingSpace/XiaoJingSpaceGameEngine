#include "OpenGLCommandBuffer.h"
#include "OpenGLUtils.h"
#include <cstring>

namespace Engine {
namespace Renderer {
namespace OpenGL {

OpenGLCommandBuffer::OpenGLCommandBuffer()
    : m_recording(false)
{
}

OpenGLCommandBuffer::~OpenGLCommandBuffer() {
}

void OpenGLCommandBuffer::Begin() {
    m_recording = true;
    m_commands.clear();
}

void OpenGLCommandBuffer::End() {
    m_recording = false;
}

void OpenGLCommandBuffer::Reset() {
    m_commands.clear();
    m_recording = false;
}

// ============================================================================
// 渲染目标设置
// ============================================================================

void OpenGLCommandBuffer::SetRenderTarget(IRenderTarget* target) {
    PushCommand(CommandType::SetRenderTarget, target);
}

void OpenGLCommandBuffer::SetRenderTargets(uint32_t count, IRenderTarget** targets) {
    struct Data {
        uint32_t count;
        IRenderTarget** targets;
    } data = { count, targets };
    PushCommand(CommandType::SetRenderTargets, data);
}

void OpenGLCommandBuffer::ClearRenderTarget(IRenderTarget* target, ClearFlags flags, const ClearValue& value) {
    struct Data {
        IRenderTarget* target;
        ClearFlags flags;
        ClearValue value;
    } data = { target, flags, value };
    PushCommand(CommandType::ClearRenderTarget, data);
}

// ============================================================================
// 视口和裁剪
// ============================================================================

void OpenGLCommandBuffer::SetViewport(const Viewport& viewport) {
    PushCommand(CommandType::SetViewport, viewport);
}

void OpenGLCommandBuffer::SetViewports(uint32_t count, const Viewport* viewports) {
    struct Data {
        uint32_t count;
        const Viewport* viewports;
    } data = { count, viewports };
    PushCommand(CommandType::SetViewports, data);
}

void OpenGLCommandBuffer::SetScissorRect(const ScissorRect& rect) {
    PushCommand(CommandType::SetScissorRect, rect);
}

void OpenGLCommandBuffer::SetScissorRects(uint32_t count, const ScissorRect* rects) {
    struct Data {
        uint32_t count;
        const ScissorRect* rects;
    } data = { count, rects };
    PushCommand(CommandType::SetScissorRects, data);
}

// ============================================================================
// 管线状态
// ============================================================================

void OpenGLCommandBuffer::SetPipelineState(IPipelineState* pipeline) {
    PushCommand(CommandType::SetPipelineState, pipeline);
}

void OpenGLCommandBuffer::SetBlendState(const BlendState& state) {
    PushCommand(CommandType::SetBlendState, state);
}

void OpenGLCommandBuffer::SetDepthStencilState(const DepthStencilState& state) {
    PushCommand(CommandType::SetDepthStencilState, state);
}

void OpenGLCommandBuffer::SetRasterizerState(const RasterizerState& state) {
    PushCommand(CommandType::SetRasterizerState, state);
}

// ============================================================================
// 资源绑定
// ============================================================================

void OpenGLCommandBuffer::SetDescriptorSet(uint32_t index, IDescriptorSet* descriptorSet) {
    struct Data {
        uint32_t index;
        IDescriptorSet* descriptorSet;
    } data = { index, descriptorSet };
    PushCommand(CommandType::SetDescriptorSet, data);
}

void OpenGLCommandBuffer::SetVertexBuffer(uint32_t slot, IBuffer* buffer, size_t offset) {
    struct Data {
        uint32_t slot;
        IBuffer* buffer;
        size_t offset;
    } data = { slot, buffer, offset };
    PushCommand(CommandType::SetVertexBuffer, data);
}

void OpenGLCommandBuffer::SetVertexBuffers(uint32_t startSlot, uint32_t count, IBuffer** buffers, const size_t* offsets) {
    struct Data {
        uint32_t startSlot;
        uint32_t count;
        IBuffer** buffers;
        const size_t* offsets;
    } data = { startSlot, count, buffers, offsets };
    PushCommand(CommandType::SetVertexBuffers, data);
}

void OpenGLCommandBuffer::SetIndexBuffer(IBuffer* buffer, size_t offset, bool is32Bit) {
    struct Data {
        IBuffer* buffer;
        size_t offset;
        bool is32Bit;
    } data = { buffer, offset, is32Bit };
    PushCommand(CommandType::SetIndexBuffer, data);
}

// ============================================================================
// 绘制命令
// ============================================================================

void OpenGLCommandBuffer::Draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance) {
    struct Data {
        uint32_t vertexCount;
        uint32_t instanceCount;
        uint32_t firstVertex;
        uint32_t firstInstance;
    } data = { vertexCount, instanceCount, firstVertex, firstInstance };
    PushCommand(CommandType::Draw, data);
}

void OpenGLCommandBuffer::DrawIndexed(uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance) {
    struct Data {
        uint32_t indexCount;
        uint32_t instanceCount;
        uint32_t firstIndex;
        int32_t vertexOffset;
        uint32_t firstInstance;
    } data = { indexCount, instanceCount, firstIndex, vertexOffset, firstInstance };
    PushCommand(CommandType::DrawIndexed, data);
}

void OpenGLCommandBuffer::DrawIndirect(IBuffer* buffer, size_t offset, uint32_t drawCount) {
    struct Data {
        IBuffer* buffer;
        size_t offset;
        uint32_t drawCount;
    } data = { buffer, offset, drawCount };
    PushCommand(CommandType::DrawIndirect, data);
}

// ============================================================================
// 计算着色器
// ============================================================================

void OpenGLCommandBuffer::Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    struct Data {
        uint32_t groupCountX;
        uint32_t groupCountY;
        uint32_t groupCountZ;
    } data = { groupCountX, groupCountY, groupCountZ };
    PushCommand(CommandType::Dispatch, data);
}

void OpenGLCommandBuffer::DispatchIndirect(IBuffer* buffer, size_t offset) {
    struct Data {
        IBuffer* buffer;
        size_t offset;
    } data = { buffer, offset };
    PushCommand(CommandType::DispatchIndirect, data);
}

// ============================================================================
// 资源传输
// ============================================================================

void OpenGLCommandBuffer::CopyBuffer(IBuffer* src, IBuffer* dst, size_t srcOffset, size_t dstOffset, size_t size) {
    struct Data {
        IBuffer* src;
        IBuffer* dst;
        size_t srcOffset;
        size_t dstOffset;
        size_t size;
    } data = { src, dst, srcOffset, dstOffset, size };
    PushCommand(CommandType::CopyBuffer, data);
}

void OpenGLCommandBuffer::CopyTexture(ITexture* src, ITexture* dst, const uint32_t* srcOffset, const uint32_t* dstOffset, const uint32_t* extent) {
    // OpenGL 不支持直接纹理复制，需要实现
    // 这里简化处理
}

void OpenGLCommandBuffer::CopyBufferToTexture(IBuffer* src, ITexture* dst, size_t bufferOffset, uint32_t mipLevel) {
    struct Data {
        IBuffer* src;
        ITexture* dst;
        size_t bufferOffset;
        uint32_t mipLevel;
    } data = { src, dst, bufferOffset, mipLevel };
    PushCommand(CommandType::CopyBufferToTexture, data);
}

void OpenGLCommandBuffer::CopyTextureToBuffer(ITexture* src, IBuffer* dst, size_t bufferOffset, uint32_t mipLevel) {
    struct Data {
        ITexture* src;
        IBuffer* dst;
        size_t bufferOffset;
        uint32_t mipLevel;
    } data = { src, dst, bufferOffset, mipLevel };
    PushCommand(CommandType::CopyTextureToBuffer, data);
}

void OpenGLCommandBuffer::Barrier() {
    PushCommand(CommandType::Barrier, nullptr);
}

// ============================================================================
// 命令执行
// ============================================================================

void OpenGLCommandBuffer::Execute() {
    for (const auto& cmd : m_commands) {
        switch (cmd.type) {
            case CommandType::SetRenderTarget: {
                auto* target = GetCommandData<IRenderTarget*>(cmd);
                if (auto* glTarget = dynamic_cast<OpenGLRenderTarget*>(target)) {
                    glTarget->Bind();
                }
                break;
            }
            case CommandType::ClearRenderTarget: {
                struct Data {
                    IRenderTarget* target;
                    ClearFlags flags;
                    ClearValue value;
                };
                const auto& data = GetCommandData<Data>(cmd);
                if (auto* glTarget = dynamic_cast<OpenGLRenderTarget*>(data.target)) {
                    glTarget->Bind();
                    GLbitfield mask = 0;
                    uint32_t flags = static_cast<uint32_t>(data.flags);
                    if (flags & static_cast<uint32_t>(ClearFlags::Color)) {
                        mask |= GL_COLOR_BUFFER_BIT;
                        glClearColor(data.value.color[0], data.value.color[1], data.value.color[2], data.value.color[3]);
                    }
                    if (flags & static_cast<uint32_t>(ClearFlags::Depth)) {
                        mask |= GL_DEPTH_BUFFER_BIT;
                        glClearDepth(data.value.depth);
                    }
                    if (flags & static_cast<uint32_t>(ClearFlags::Stencil)) {
                        mask |= GL_STENCIL_BUFFER_BIT;
                        glClearStencil(data.value.stencil);
                    }
                    glClear(mask);
                }
                break;
            }
            case CommandType::SetViewport: {
                const auto& viewport = GetCommandData<Viewport>(cmd);
                glViewport(static_cast<GLint>(viewport.x), static_cast<GLint>(viewport.y),
                          static_cast<GLsizei>(viewport.width), static_cast<GLsizei>(viewport.height));
                glDepthRange(viewport.minDepth, viewport.maxDepth);
                break;
            }
            case CommandType::SetPipelineState: {
                auto* pipeline = GetCommandData<IPipelineState*>(cmd);
                if (auto* glPipeline = dynamic_cast<OpenGLPipelineState*>(pipeline)) {
                    glUseProgram(glPipeline->GetProgram());
                    glPipeline->ApplyBlendState();
                    glPipeline->ApplyDepthStencilState();
                    glPipeline->ApplyRasterizerState();
                }
                break;
            }
            case CommandType::SetDescriptorSet: {
                struct Data {
                    uint32_t index;
                    IDescriptorSet* descriptorSet;
                };
                const auto& data = GetCommandData<Data>(cmd);
                if (auto* glDescSet = dynamic_cast<OpenGLDescriptorSet*>(data.descriptorSet)) {
                    glDescSet->Bind();
                }
                break;
            }
            case CommandType::SetIndexBuffer: {
                struct Data {
                    IBuffer* buffer;
                    size_t offset;
                    bool is32Bit;
                };
                const auto& data = GetCommandData<Data>(cmd);
                if (auto* glBuffer = dynamic_cast<OpenGLBuffer*>(data.buffer)) {
                    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, glBuffer->GetHandle());
                }
                break;
            }
            case CommandType::Draw: {
                struct Data {
                    uint32_t vertexCount;
                    uint32_t instanceCount;
                    uint32_t firstVertex;
                    uint32_t firstInstance;
                };
                const auto& data = GetCommandData<Data>(cmd);
                if (data.instanceCount > 1) {
                    glDrawArraysInstancedBaseInstance(GL_TRIANGLES, data.firstVertex, data.vertexCount,
                                                      data.instanceCount, data.firstInstance);
                } else {
                    glDrawArrays(GL_TRIANGLES, data.firstVertex, data.vertexCount);
                }
                break;
            }
            case CommandType::DrawIndexed: {
                struct Data {
                    uint32_t indexCount;
                    uint32_t instanceCount;
                    uint32_t firstIndex;
                    int32_t vertexOffset;
                    uint32_t firstInstance;
                };
                const auto& data = GetCommandData<Data>(cmd);
                GLenum indexType = GL_UNSIGNED_INT; // 简化处理
                if (data.instanceCount > 1) {
                    glDrawElementsInstancedBaseVertexBaseInstance(GL_TRIANGLES, data.indexCount, indexType,
                                                                  reinterpret_cast<void*>(data.firstIndex * sizeof(uint32_t)),
                                                                  data.instanceCount, data.vertexOffset, data.firstInstance);
                } else {
                    glDrawElementsBaseVertex(GL_TRIANGLES, data.indexCount, indexType,
                                           reinterpret_cast<void*>(data.firstIndex * sizeof(uint32_t)),
                                           data.vertexOffset);
                }
                break;
            }
            case CommandType::Dispatch: {
                struct Data {
                    uint32_t groupCountX;
                    uint32_t groupCountY;
                    uint32_t groupCountZ;
                };
                const auto& data = GetCommandData<Data>(cmd);
                glDispatchCompute(data.groupCountX, data.groupCountY, data.groupCountZ);
                break;
            }
            case CommandType::Barrier: {
                glMemoryBarrier(GL_ALL_BARRIER_BITS);
                break;
            }
            default:
                // 其他命令暂未实现
                break;
        }
    }
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
