#pragma once

#include "../RenderAPI.h"
#include "OpenGLRenderTarget.h"
#include "OpenGLPipelineState.h"
#include "OpenGLDescriptorSet.h"
#include "OpenGLBuffer.h"
#include "OpenGLUtils.h"
#include <vector>
#include <variant>
#include <memory>

namespace Engine {
namespace Renderer {
namespace OpenGL {

/**
 * OpenGL 命令缓冲区实现
 * OpenGL 是立即模式，这里模拟命令缓冲区
 */
class OpenGLCommandBuffer : public ICommandBuffer {
public:
    OpenGLCommandBuffer();
    ~OpenGLCommandBuffer() override;

    // ICommandBuffer interface
    void Begin() override;
    void End() override;
    void Reset() override;
    
    void SetRenderTarget(IRenderTarget* target) override;
    void SetRenderTargets(uint32_t count, IRenderTarget** targets) override;
    void ClearRenderTarget(IRenderTarget* target, ClearFlags flags, const ClearValue& value) override;
    
    void SetViewport(const Viewport& viewport) override;
    void SetViewports(uint32_t count, const Viewport* viewports) override;
    void SetScissorRect(const ScissorRect& rect) override;
    void SetScissorRects(uint32_t count, const ScissorRect* rects) override;
    
    void SetPipelineState(IPipelineState* pipeline) override;
    void SetBlendState(const BlendState& state) override;
    void SetDepthStencilState(const DepthStencilState& state) override;
    void SetRasterizerState(const RasterizerState& state) override;
    
    void SetDescriptorSet(uint32_t index, IDescriptorSet* descriptorSet) override;
    void SetVertexBuffer(uint32_t slot, IBuffer* buffer, size_t offset = 0) override;
    void SetVertexBuffers(uint32_t startSlot, uint32_t count, IBuffer** buffers, const size_t* offsets = nullptr) override;
    void SetIndexBuffer(IBuffer* buffer, size_t offset = 0, bool is32Bit = false) override;
    
    void Draw(uint32_t vertexCount, uint32_t instanceCount = 1, uint32_t firstVertex = 0, uint32_t firstInstance = 0) override;
    void DrawIndexed(uint32_t indexCount, uint32_t instanceCount = 1, uint32_t firstIndex = 0, int32_t vertexOffset = 0, uint32_t firstInstance = 0) override;
    void DrawIndirect(IBuffer* buffer, size_t offset, uint32_t drawCount = 1) override;
    
    void Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) override;
    void DispatchIndirect(IBuffer* buffer, size_t offset) override;
    
    void CopyBuffer(IBuffer* src, IBuffer* dst, size_t srcOffset, size_t dstOffset, size_t size) override;
    void CopyTexture(ITexture* src, ITexture* dst, const uint32_t* srcOffset, const uint32_t* dstOffset, const uint32_t* extent) override;
    void CopyBufferToTexture(IBuffer* src, ITexture* dst, size_t bufferOffset, uint32_t mipLevel = 0) override;
    void CopyTextureToBuffer(ITexture* src, IBuffer* dst, size_t bufferOffset, uint32_t mipLevel = 0) override;
    
    void Barrier() override;

    // OpenGL specific
    void Execute();

private:
    enum class CommandType {
        SetRenderTarget,
        SetRenderTargets,
        ClearRenderTarget,
        SetViewport,
        SetViewports,
        SetScissorRect,
        SetScissorRects,
        SetPipelineState,
        SetBlendState,
        SetDepthStencilState,
        SetRasterizerState,
        SetDescriptorSet,
        SetVertexBuffer,
        SetVertexBuffers,
        SetIndexBuffer,
        Draw,
        DrawIndexed,
        DrawIndirect,
        Dispatch,
        DispatchIndirect,
        CopyBuffer,
        CopyTexture,
        CopyBufferToTexture,
        CopyTextureToBuffer,
        Barrier
    };
    
    struct Command {
        CommandType type;
        std::vector<uint8_t> data;
    };
    
    std::vector<Command> m_commands;
    bool m_recording;
    
    template<typename T>
    void PushCommand(CommandType type, const T& data) {
        Command cmd;
        cmd.type = type;
        cmd.data.resize(sizeof(T));
        std::memcpy(cmd.data.data(), &data, sizeof(T));
        m_commands.push_back(std::move(cmd));
    }
    
    template<typename T>
    const T& GetCommandData(const Command& cmd) const {
        return *reinterpret_cast<const T*>(cmd.data.data());
    }
};

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
