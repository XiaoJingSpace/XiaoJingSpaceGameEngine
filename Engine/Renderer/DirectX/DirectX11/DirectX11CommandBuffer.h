#pragma once

#include "../../RenderAPI.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace Engine {
namespace Renderer {
namespace DirectX11 {

class DirectX11RenderAPI;

/**
 * DirectX 11 命令缓冲区实现
 * 使用 Deferred Context 支持多线程
 */
class DirectX11CommandBuffer : public ICommandBuffer {
public:
    DirectX11CommandBuffer(DirectX11RenderAPI* api, bool primary);
    ~DirectX11CommandBuffer() override;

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

    // DirectX 11 specific
    ID3D11DeviceContext* GetContext() const { return m_context.Get(); }
    ComPtr<ID3D11CommandList> Finish() const;

private:
    DirectX11RenderAPI* m_api;
    ComPtr<ID3D11DeviceContext> m_context;
    bool m_primary;
    bool m_recording;
};

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
