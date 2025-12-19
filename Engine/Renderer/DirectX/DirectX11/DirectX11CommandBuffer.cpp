#include "DirectX11CommandBuffer.h"
#include "DirectX11RenderAPI.h"
#include "DirectX11RenderTarget.h"
#include "DirectX11PipelineState.h"
#include "DirectX11DescriptorSet.h"
#include "DirectX11Buffer.h"
#include "DirectX11Texture.h"
#include "DirectX11Utils.h"
#include <cstring>
#include <algorithm>

namespace Engine {
namespace Renderer {
namespace DirectX11 {

DirectX11CommandBuffer::DirectX11CommandBuffer(DirectX11RenderAPI* api, bool primary)
    : m_api(api)
    , m_primary(primary)
    , m_recording(false)
{
    if (primary) {
        m_context = m_api->GetImmediateContext();
    } else {
        // 创建 Deferred Context
        m_api->GetDevice()->CreateDeferredContext(0, m_context.GetAddressOf());
    }
}

DirectX11CommandBuffer::~DirectX11CommandBuffer() {
}

void DirectX11CommandBuffer::Begin() {
    m_recording = true;
}

void DirectX11CommandBuffer::End() {
    m_recording = false;
}

void DirectX11CommandBuffer::Reset() {
    if (m_context && !m_primary) {
        m_context->ClearState();
    }
    m_recording = false;
}

ComPtr<ID3D11CommandList> DirectX11CommandBuffer::Finish() const {
    ComPtr<ID3D11CommandList> commandList;
    if (m_context && !m_primary) {
        m_context->FinishCommandList(FALSE, commandList.GetAddressOf());
    }
    return commandList;
}

void DirectX11CommandBuffer::SetRenderTarget(IRenderTarget* target) {
    auto* dx11Target = dynamic_cast<DirectX11RenderTarget*>(target);
    if (dx11Target) {
        dx11Target->Bind();
    }
}

void DirectX11CommandBuffer::SetRenderTargets(uint32_t count, IRenderTarget** targets) {
    if (count > 0) {
        SetRenderTarget(targets[0]);
    }
}

void DirectX11CommandBuffer::ClearRenderTarget(IRenderTarget* target, ClearFlags flags, const ClearValue& value) {
    auto* dx11Target = dynamic_cast<DirectX11RenderTarget*>(target);
    if (!dx11Target) return;
    
    uint32_t flagsValue = static_cast<uint32_t>(flags);
    if (flagsValue & static_cast<uint32_t>(ClearFlags::Color)) {
        for (uint32_t i = 0; i < dx11Target->GetDesc().colorBufferCount; ++i) {
            ITexture* texture = dx11Target->GetColorTexture(i);
            ID3D11RenderTargetView* rtv = texture ? 
                dynamic_cast<DirectX11Texture*>(texture)->GetRTV() : nullptr;
            if (rtv) {
                m_context->ClearRenderTargetView(rtv, value.color);
            }
        }
    }
    
    if ((flagsValue & static_cast<uint32_t>(ClearFlags::Depth)) || (flagsValue & static_cast<uint32_t>(ClearFlags::Stencil))) {
        ITexture* depthTexture = dx11Target->GetDepthTexture();
        ID3D11DepthStencilView* dsv = depthTexture ?
            dynamic_cast<DirectX11Texture*>(depthTexture)->GetDSV() : nullptr;
        if (dsv) {
            UINT clearFlags = 0;
            if (flagsValue & static_cast<uint32_t>(ClearFlags::Depth)) clearFlags |= D3D11_CLEAR_DEPTH;
            if (flagsValue & static_cast<uint32_t>(ClearFlags::Stencil)) clearFlags |= D3D11_CLEAR_STENCIL;
            m_context->ClearDepthStencilView(dsv, clearFlags, value.depth, value.stencil);
        }
    }
}

void DirectX11CommandBuffer::SetViewport(const Viewport& viewport) {
    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = viewport.x;
    vp.TopLeftY = viewport.y;
    vp.Width = viewport.width;
    vp.Height = viewport.height;
    vp.MinDepth = viewport.minDepth;
    vp.MaxDepth = viewport.maxDepth;
    
    m_context->RSSetViewports(1, &vp);
}

void DirectX11CommandBuffer::SetViewports(uint32_t count, const Viewport* viewports) {
    std::vector<D3D11_VIEWPORT> vps(count);
    for (uint32_t i = 0; i < count; i++) {
        vps[i].TopLeftX = viewports[i].x;
        vps[i].TopLeftY = viewports[i].y;
        vps[i].Width = viewports[i].width;
        vps[i].Height = viewports[i].height;
        vps[i].MinDepth = viewports[i].minDepth;
        vps[i].MaxDepth = viewports[i].maxDepth;
    }
    m_context->RSSetViewports(count, vps.data());
}

void DirectX11CommandBuffer::SetScissorRect(const ScissorRect& rect) {
    D3D11_RECT d3dRect = {};
    d3dRect.left = rect.x;
    d3dRect.top = rect.y;
    d3dRect.right = rect.x + rect.width;
    d3dRect.bottom = rect.y + rect.height;
    
    m_context->RSSetScissorRects(1, &d3dRect);
}

void DirectX11CommandBuffer::SetScissorRects(uint32_t count, const ScissorRect* rects) {
    std::vector<D3D11_RECT> d3dRects(count);
    for (uint32_t i = 0; i < count; i++) {
        d3dRects[i].left = rects[i].x;
        d3dRects[i].top = rects[i].y;
        d3dRects[i].right = rects[i].x + rects[i].width;
        d3dRects[i].bottom = rects[i].y + rects[i].height;
    }
    m_context->RSSetScissorRects(count, d3dRects.data());
}

void DirectX11CommandBuffer::SetPipelineState(IPipelineState* pipeline) {
    auto* dx11Pipeline = dynamic_cast<DirectX11PipelineState*>(pipeline);
    if (dx11Pipeline) {
        dx11Pipeline->Apply();
    }
}

void DirectX11CommandBuffer::SetBlendState(const BlendState& state) {
    // Blend state 在 Pipeline 中设置
}

void DirectX11CommandBuffer::SetDepthStencilState(const DepthStencilState& state) {
    // Depth stencil state 在 Pipeline 中设置
}

void DirectX11CommandBuffer::SetRasterizerState(const RasterizerState& state) {
    // Rasterizer state 在 Pipeline 中设置
}

void DirectX11CommandBuffer::SetDescriptorSet(uint32_t index, IDescriptorSet* descriptorSet) {
    auto* dx11DescSet = dynamic_cast<DirectX11DescriptorSet*>(descriptorSet);
    if (dx11DescSet) {
        dx11DescSet->Bind();
    }
}

void DirectX11CommandBuffer::SetVertexBuffer(uint32_t slot, IBuffer* buffer, size_t offset) {
    auto* dx11Buffer = dynamic_cast<DirectX11Buffer*>(buffer);
    if (!dx11Buffer) return;
    
    ID3D11Buffer* d3dBuffer = dx11Buffer->GetBuffer();
    // Note: Stride should be obtained from PipelineState's input layout
    // For now, using 0 means tightly packed vertices (works if vertex data is tightly packed)
    UINT stride = 0;
    UINT d3dOffset = static_cast<UINT>(offset);
    m_context->IASetVertexBuffers(slot, 1, &d3dBuffer, &stride, &d3dOffset);
}

void DirectX11CommandBuffer::SetVertexBuffers(uint32_t startSlot, uint32_t count, IBuffer** buffers, const size_t* offsets) {
    std::vector<ID3D11Buffer*> d3dBuffers(count);
    // Note: Stride should be obtained from PipelineState's input layout
    // For now, using 0 means tightly packed vertices (works if vertex data is tightly packed)
    std::vector<UINT> strides(count, 0);
    std::vector<UINT> d3dOffsets(count);
    
    for (uint32_t i = 0; i < count; i++) {
        auto* dx11Buffer = dynamic_cast<DirectX11Buffer*>(buffers[i]);
        d3dBuffers[i] = dx11Buffer ? dx11Buffer->GetBuffer() : nullptr;
        d3dOffsets[i] = offsets ? static_cast<UINT>(offsets[i]) : 0;
    }
    
    m_context->IASetVertexBuffers(startSlot, count, d3dBuffers.data(), strides.data(), d3dOffsets.data());
}

void DirectX11CommandBuffer::SetIndexBuffer(IBuffer* buffer, size_t offset, bool is32Bit) {
    auto* dx11Buffer = dynamic_cast<DirectX11Buffer*>(buffer);
    if (!dx11Buffer) return;
    
    DXGI_FORMAT format = is32Bit ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
    m_context->IASetIndexBuffer(dx11Buffer->GetBuffer(), format, static_cast<UINT>(offset));
}

void DirectX11CommandBuffer::Draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance) {
    if (instanceCount > 1) {
        m_context->DrawInstanced(vertexCount, instanceCount, firstVertex, firstInstance);
    } else {
        m_context->Draw(vertexCount, firstVertex);
    }
}

void DirectX11CommandBuffer::DrawIndexed(uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance) {
    if (instanceCount > 1) {
        m_context->DrawIndexedInstanced(indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
    } else {
        m_context->DrawIndexed(indexCount, firstIndex, vertexOffset);
    }
}

void DirectX11CommandBuffer::DrawIndirect(IBuffer* buffer, size_t offset, uint32_t drawCount) {
    // DirectX 11 不支持间接绘制，需要模拟
    // TODO: 实现间接绘制模拟
}

void DirectX11CommandBuffer::Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    m_context->Dispatch(groupCountX, groupCountY, groupCountZ);
}

void DirectX11CommandBuffer::DispatchIndirect(IBuffer* buffer, size_t offset) {
    auto* dx11Buffer = dynamic_cast<DirectX11Buffer*>(buffer);
    if (dx11Buffer) {
        m_context->DispatchIndirect(dx11Buffer->GetBuffer(), static_cast<UINT>(offset));
    }
}

void DirectX11CommandBuffer::CopyBuffer(IBuffer* src, IBuffer* dst, size_t srcOffset, size_t dstOffset, size_t size) {
    auto* dx11Src = dynamic_cast<DirectX11Buffer*>(src);
    auto* dx11Dst = dynamic_cast<DirectX11Buffer*>(dst);
    if (!dx11Src || !dx11Dst) return;
    
    D3D11_BOX box = {};
    box.left = static_cast<UINT>(srcOffset);
    box.right = static_cast<UINT>(srcOffset + size);
    
    m_context->CopySubresourceRegion(
        dx11Dst->GetBuffer(), 0, static_cast<UINT>(dstOffset), 0, 0,
        dx11Src->GetBuffer(), 0, &box
    );
}

void DirectX11CommandBuffer::CopyTexture(ITexture* src, ITexture* dst, const uint32_t* srcOffset, const uint32_t* dstOffset, const uint32_t* extent) {
    auto* dx11Src = dynamic_cast<DirectX11Texture*>(src);
    auto* dx11Dst = dynamic_cast<DirectX11Texture*>(dst);
    if (!dx11Src || !dx11Dst) return;
    
    ID3D11Texture2D* srcTexture = dx11Src->GetTexture();
    ID3D11Texture2D* dstTexture = dx11Dst->GetTexture();
    if (!srcTexture || !dstTexture) return;
    
    if (srcOffset && dstOffset && extent) {
        // Copy specific region
        D3D11_BOX srcBox = {};
        srcBox.left = srcOffset[0];
        srcBox.top = srcOffset[1];
        srcBox.front = srcOffset[2];
        srcBox.right = srcOffset[0] + extent[0];
        srcBox.bottom = srcOffset[1] + extent[1];
        srcBox.back = srcOffset[2] + extent[2];
        
        m_context->CopySubresourceRegion(
            dstTexture, 0, dstOffset[0], dstOffset[1], dstOffset[2],
            srcTexture, 0, &srcBox
        );
    } else {
        // Copy entire texture
        m_context->CopyResource(dstTexture, srcTexture);
    }
}

void DirectX11CommandBuffer::CopyBufferToTexture(IBuffer* src, ITexture* dst, size_t bufferOffset, uint32_t mipLevel) {
    auto* dx11Buffer = dynamic_cast<DirectX11Buffer*>(src);
    auto* dx11Texture = dynamic_cast<DirectX11Texture*>(dst);
    if (!dx11Buffer || !dx11Texture) return;
    
    ID3D11Buffer* buffer = dx11Buffer->GetBuffer();
    ID3D11Texture2D* texture = dx11Texture->GetTexture();
    if (!buffer || !texture) return;
    
    const TextureDesc& desc = dx11Texture->GetDesc();
    
    // Map buffer to get data pointer
    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = m_context->Map(buffer, 0, D3D11_MAP_READ, 0, &mapped);
    if (SUCCEEDED(hr)) {
        const uint8_t* srcData = static_cast<const uint8_t*>(mapped.pData) + bufferOffset;
        
        // Calculate subresource index
        UINT subresource = D3D11CalcSubresource(mipLevel, 0, desc.mipLevels);
        
        // Update texture subresource
        m_context->UpdateSubresource(texture, subresource, nullptr, srcData, mapped.RowPitch, mapped.DepthPitch);
        
        m_context->Unmap(buffer, 0);
    }
}

void DirectX11CommandBuffer::CopyTextureToBuffer(ITexture* src, IBuffer* dst, size_t bufferOffset, uint32_t mipLevel) {
    auto* dx11Texture = dynamic_cast<DirectX11Texture*>(src);
    auto* dx11Buffer = dynamic_cast<DirectX11Buffer*>(dst);
    if (!dx11Texture || !dx11Buffer) return;
    
    ID3D11Texture2D* texture = dx11Texture->GetTexture();
    ID3D11Buffer* buffer = dx11Buffer->GetBuffer();
    if (!texture || !buffer) return;
    
    const TextureDesc& desc = dx11Texture->GetDesc();
    
    // Create staging texture for readback
    D3D11_TEXTURE2D_DESC texDesc = {};
    texture->GetDesc(&texDesc);
    
    texDesc.Usage = D3D11_USAGE_STAGING;
    texDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    texDesc.BindFlags = 0;
    
    ComPtr<ID3D11Texture2D> stagingTexture;
    HRESULT hr = m_api->GetDevice()->CreateTexture2D(&texDesc, nullptr, stagingTexture.GetAddressOf());
    if (FAILED(hr)) return;
    
    // Copy texture to staging
    UINT subresource = D3D11CalcSubresource(mipLevel, 0, desc.mipLevels);
    m_context->CopySubresourceRegion(stagingTexture.Get(), subresource, 0, 0, 0, texture, subresource, nullptr);
    
    // Map staging texture and copy to buffer
    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = m_context->Map(stagingTexture.Get(), subresource, D3D11_MAP_READ, 0, &mapped);
    if (SUCCEEDED(hr)) {
        // Map buffer for write
        D3D11_MAPPED_SUBRESOURCE bufferMapped;
        hr = m_context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &bufferMapped);
        if (SUCCEEDED(hr)) {
            uint8_t* dstData = static_cast<uint8_t*>(bufferMapped.pData) + bufferOffset;
            const uint8_t* srcData = static_cast<const uint8_t*>(mapped.pData);
            
            // Copy row by row
            uint32_t rowPitch = (mapped.RowPitch < bufferMapped.RowPitch) ? mapped.RowPitch : bufferMapped.RowPitch;
            for (UINT row = 0; row < texDesc.Height; ++row) {
                ::std::memcpy(dstData + row * bufferMapped.RowPitch, srcData + row * mapped.RowPitch, rowPitch);
            }
            
            m_context->Unmap(buffer, 0);
        }
        m_context->Unmap(stagingTexture.Get(), subresource);
    }
}

void DirectX11CommandBuffer::Barrier() {
    // DirectX 11 不需要显式屏障
}

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
