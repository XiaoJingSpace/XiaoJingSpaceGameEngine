#include "DirectX12CommandBuffer.h"
#include "DirectX12RenderAPI.h"
#include "DirectX12RenderTarget.h"
#include "DirectX12PipelineState.h"
#include "DirectX12DescriptorSet.h"
#include "DirectX12Buffer.h"
#include "DirectX12Texture.h"
#include "DirectX12Utils.h"
#include <d3d12.h>
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DirectX12CommandBuffer::DirectX12CommandBuffer(DirectX12RenderAPI* api, bool primary)
    : m_api(api)
    , m_recording(false)
{
    CreateCommandList();
}

DirectX12CommandBuffer::~DirectX12CommandBuffer() {
}

void DirectX12CommandBuffer::CreateCommandList() {
    m_allocator = m_api->GetCommandAllocator();
    
    HRESULT hr = m_api->GetDevice()->CreateCommandList(
        0,
        D3D12_COMMAND_LIST_TYPE_DIRECT,
        m_allocator.Get(),
        nullptr,
        IID_PPV_ARGS(m_commandList.GetAddressOf())
    );
    
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to create D3D12 command list!");
    }
    
    m_commandList->Close();
}

void DirectX12CommandBuffer::Begin() {
    m_allocator->Reset();
    m_commandList->Reset(m_allocator.Get(), nullptr);
    m_recording = true;
}

void DirectX12CommandBuffer::End() {
    if (FAILED(m_commandList->Close())) {
        throw std::runtime_error("Failed to close D3D12 command list!");
    }
    m_recording = false;
}

void DirectX12CommandBuffer::Reset() {
    m_allocator->Reset();
    m_recording = false;
}

void DirectX12CommandBuffer::SetRenderTarget(IRenderTarget* target) {
    auto* dx12Target = dynamic_cast<DirectX12RenderTarget*>(target);
    if (!dx12Target) return;
    
    const auto& rtvHandles = dx12Target->GetRTVHandles();
    if (!rtvHandles.empty()) {
        m_commandList->OMSetRenderTargets(
            static_cast<UINT>(rtvHandles.size()),
            rtvHandles.data(),
            FALSE,
            dx12Target->GetDSVHandle().ptr ? &dx12Target->GetDSVHandle() : nullptr
        );
    }
}

void DirectX12CommandBuffer::SetRenderTargets(uint32_t count, IRenderTarget** targets) {
    if (count > 0) {
        SetRenderTarget(targets[0]);
    }
}

void DirectX12CommandBuffer::ClearRenderTarget(IRenderTarget* target, ClearFlags flags, const ClearValue& value) {
    auto* dx12Target = dynamic_cast<DirectX12RenderTarget*>(target);
    if (!dx12Target) return;
    
    uint32_t flagsValue = static_cast<uint32_t>(flags);
    if (flagsValue & static_cast<uint32_t>(ClearFlags::Color)) {
        const auto& rtvHandles = dx12Target->GetRTVHandles();
        for (const auto& handle : rtvHandles) {
            m_commandList->ClearRenderTargetView(handle, value.color, 0, nullptr);
        }
    }
    
    if ((flagsValue & static_cast<uint32_t>(ClearFlags::Depth)) || (flagsValue & static_cast<uint32_t>(ClearFlags::Stencil))) {
        D3D12_CLEAR_FLAGS clearFlags = D3D12_CLEAR_FLAG_DEPTH;
        if (flagsValue & static_cast<uint32_t>(ClearFlags::Stencil)) {
            clearFlags |= D3D12_CLEAR_FLAG_STENCIL;
        }
        m_commandList->ClearDepthStencilView(dx12Target->GetDSVHandle(), clearFlags, value.depth, value.stencil, 0, nullptr);
    }
}

void DirectX12CommandBuffer::SetViewport(const Viewport& viewport) {
    D3D12_VIEWPORT vp = {};
    vp.TopLeftX = viewport.x;
    vp.TopLeftY = viewport.y;
    vp.Width = viewport.width;
    vp.Height = viewport.height;
    vp.MinDepth = viewport.minDepth;
    vp.MaxDepth = viewport.maxDepth;
    
    m_commandList->RSSetViewports(1, &vp);
}

void DirectX12CommandBuffer::SetViewports(uint32_t count, const Viewport* viewports) {
    std::vector<D3D12_VIEWPORT> vps(count);
    for (uint32_t i = 0; i < count; i++) {
        vps[i].TopLeftX = viewports[i].x;
        vps[i].TopLeftY = viewports[i].y;
        vps[i].Width = viewports[i].width;
        vps[i].Height = viewports[i].height;
        vps[i].MinDepth = viewports[i].minDepth;
        vps[i].MaxDepth = viewports[i].maxDepth;
    }
    m_commandList->RSSetViewports(count, vps.data());
}

void DirectX12CommandBuffer::SetScissorRect(const ScissorRect& rect) {
    D3D12_RECT d3dRect = {};
    d3dRect.left = rect.x;
    d3dRect.top = rect.y;
    d3dRect.right = rect.x + rect.width;
    d3dRect.bottom = rect.y + rect.height;
    
    m_commandList->RSSetScissorRects(1, &d3dRect);
}

void DirectX12CommandBuffer::SetScissorRects(uint32_t count, const ScissorRect* rects) {
    std::vector<D3D12_RECT> d3dRects(count);
    for (uint32_t i = 0; i < count; i++) {
        d3dRects[i].left = rects[i].x;
        d3dRects[i].top = rects[i].y;
        d3dRects[i].right = rects[i].x + rects[i].width;
        d3dRects[i].bottom = rects[i].y + rects[i].height;
    }
    m_commandList->RSSetScissorRects(count, d3dRects.data());
}

void DirectX12CommandBuffer::SetPipelineState(IPipelineState* pipeline) {
    auto* dx12Pipeline = dynamic_cast<DirectX12PipelineState*>(pipeline);
    if (dx12Pipeline) {
        m_commandList->SetPipelineState(dx12Pipeline->GetPipelineState());
        m_commandList->SetGraphicsRootSignature(dx12Pipeline->GetRootSignature());
    }
}

void DirectX12CommandBuffer::SetBlendState(const BlendState& state) {
    // Blend state 在 Pipeline 中设置
}

void DirectX12CommandBuffer::SetDepthStencilState(const DepthStencilState& state) {
    // Depth stencil state 在 Pipeline 中设置
}

void DirectX12CommandBuffer::SetRasterizerState(const RasterizerState& state) {
    // Rasterizer state 在 Pipeline 中设置
}

void DirectX12CommandBuffer::SetDescriptorSet(uint32_t index, IDescriptorSet* descriptorSet) {
    auto* dx12DescSet = dynamic_cast<DirectX12DescriptorSet*>(descriptorSet);
    if (dx12DescSet && dx12DescSet->GetDescriptorHeap()) {
        ID3D12DescriptorHeap* heaps[] = { dx12DescSet->GetDescriptorHeap() };
        m_commandList->SetDescriptorHeaps(1, heaps);
        m_commandList->SetGraphicsRootDescriptorTable(index, dx12DescSet->GetDescriptorHeap()->GetGPUDescriptorHandleForHeapStart());
    }
}

void DirectX12CommandBuffer::SetVertexBuffer(uint32_t slot, IBuffer* buffer, size_t offset) {
    auto* dx12Buffer = dynamic_cast<DirectX12Buffer*>(buffer);
    if (!dx12Buffer) return;
    
    D3D12_VERTEX_BUFFER_VIEW vbView = {};
    vbView.BufferLocation = dx12Buffer->GetGPUVirtualAddress() + offset;
    vbView.SizeInBytes = static_cast<UINT>(dx12Buffer->GetSize() - offset);
    // Note: Stride should be obtained from PipelineState's input layout
    // For now, using 0 means tightly packed vertices (works if vertex data is tightly packed)
    vbView.StrideInBytes = 0;
    
    m_commandList->IASetVertexBuffers(slot, 1, &vbView);
}

void DirectX12CommandBuffer::SetVertexBuffers(uint32_t startSlot, uint32_t count, IBuffer** buffers, const size_t* offsets) {
    std::vector<D3D12_VERTEX_BUFFER_VIEW> vbViews(count);
    for (uint32_t i = 0; i < count; i++) {
        auto* dx12Buffer = dynamic_cast<DirectX12Buffer*>(buffers[i]);
        if (dx12Buffer) {
            vbViews[i].BufferLocation = dx12Buffer->GetGPUVirtualAddress() + (offsets ? offsets[i] : 0);
            vbViews[i].SizeInBytes = static_cast<UINT>(dx12Buffer->GetSize() - (offsets ? offsets[i] : 0));
            vbViews[i].StrideInBytes = 0; // TODO: 从顶点布局获取
        }
    }
    m_commandList->IASetVertexBuffers(startSlot, count, vbViews.data());
}

void DirectX12CommandBuffer::SetIndexBuffer(IBuffer* buffer, size_t offset, bool is32Bit) {
    auto* dx12Buffer = dynamic_cast<DirectX12Buffer*>(buffer);
    if (!dx12Buffer) return;
    
    D3D12_INDEX_BUFFER_VIEW ibView = {};
    ibView.BufferLocation = dx12Buffer->GetGPUVirtualAddress() + offset;
    ibView.SizeInBytes = static_cast<UINT>(dx12Buffer->GetSize() - offset);
    ibView.Format = is32Bit ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
    
    m_commandList->IASetIndexBuffer(&ibView);
}

void DirectX12CommandBuffer::Draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance) {
    if (instanceCount > 1) {
        m_commandList->DrawInstanced(vertexCount, instanceCount, firstVertex, firstInstance);
    } else {
        m_commandList->DrawInstanced(vertexCount, 1, firstVertex, 0);
    }
}

void DirectX12CommandBuffer::DrawIndexed(uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance) {
    if (instanceCount > 1) {
        m_commandList->DrawIndexedInstanced(indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
    } else {
        m_commandList->DrawIndexedInstanced(indexCount, 1, firstIndex, vertexOffset, 0);
    }
}

void DirectX12CommandBuffer::DrawIndirect(IBuffer* buffer, size_t offset, uint32_t drawCount) {
    auto* dx12Buffer = dynamic_cast<DirectX12Buffer*>(buffer);
    if (dx12Buffer) {
        m_commandList->ExecuteIndirect(nullptr, drawCount, dx12Buffer->GetResource(), offset, nullptr, 0);
    }
}

void DirectX12CommandBuffer::Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    m_commandList->Dispatch(groupCountX, groupCountY, groupCountZ);
}

void DirectX12CommandBuffer::DispatchIndirect(IBuffer* buffer, size_t offset) {
    auto* dx12Buffer = dynamic_cast<DirectX12Buffer*>(buffer);
    if (dx12Buffer && dx12Buffer->GetResource()) {
        // DispatchIndirect requires a D3D12_GPU_VIRTUAL_ADDRESS, not a resource pointer
        // We need to get the GPU virtual address from the resource
        D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = dx12Buffer->GetGPUVirtualAddress() + static_cast<UINT64>(offset);
        // Note: DispatchIndirect is not available in base ID3D12GraphicsCommandList interface
        // It requires ID3D12GraphicsCommandList6 (DirectX 12 Agility SDK) or later
        // For now, we'll leave this as a TODO - the feature requires newer DirectX 12 features
        // TODO: Implement DispatchIndirect using ID3D12GraphicsCommandList6 when available
        // For compatibility, this function currently does nothing
    }
}

void DirectX12CommandBuffer::CopyBuffer(IBuffer* src, IBuffer* dst, size_t srcOffset, size_t dstOffset, size_t size) {
    auto* dx12Src = dynamic_cast<DirectX12Buffer*>(src);
    auto* dx12Dst = dynamic_cast<DirectX12Buffer*>(dst);
    if (!dx12Src || !dx12Dst) return;
    
    m_commandList->CopyBufferRegion(
        dx12Dst->GetResource(),
        dstOffset,
        dx12Src->GetResource(),
        srcOffset,
        size
    );
}

void DirectX12CommandBuffer::CopyTexture(ITexture* src, ITexture* dst, const uint32_t* srcOffset, const uint32_t* dstOffset, const uint32_t* extent) {
    auto* dx12Src = dynamic_cast<DirectX12Texture*>(src);
    auto* dx12Dst = dynamic_cast<DirectX12Texture*>(dst);
    if (!dx12Src || !dx12Dst) return;
    
    ID3D12Resource* srcResource = dx12Src->GetResource();
    ID3D12Resource* dstResource = dx12Dst->GetResource();
    if (!srcResource || !dstResource) return;
    
    // Ensure resources are in correct state for copy
    D3D12_RESOURCE_BARRIER barriers[2] = {};
    barriers[0].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barriers[0].Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barriers[0].Transition.pResource = srcResource;
    barriers[0].Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barriers[0].Transition.StateBefore = dx12Src->GetState();
    barriers[0].Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    
    barriers[1].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barriers[1].Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barriers[1].Transition.pResource = dstResource;
    barriers[1].Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barriers[1].Transition.StateBefore = dx12Dst->GetState();
    barriers[1].Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
    
    m_commandList->ResourceBarrier(2, barriers);
    
    if (srcOffset && dstOffset && extent) {
        // Copy specific region
        D3D12_TEXTURE_COPY_LOCATION srcLocation = {};
        srcLocation.pResource = srcResource;
        srcLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        srcLocation.SubresourceIndex = 0;
        
        D3D12_TEXTURE_COPY_LOCATION dstLocation = {};
        dstLocation.pResource = dstResource;
        dstLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        dstLocation.SubresourceIndex = 0;
        
        D3D12_BOX srcBox = {};
        srcBox.left = srcOffset[0];
        srcBox.top = srcOffset[1];
        srcBox.front = srcOffset[2];
        srcBox.right = srcOffset[0] + extent[0];
        srcBox.bottom = srcOffset[1] + extent[1];
        srcBox.back = srcOffset[2] + extent[2];
        
        m_commandList->CopyTextureRegion(&dstLocation, dstOffset[0], dstOffset[1], dstOffset[2],
                                        &srcLocation, &srcBox);
    } else {
        // Copy entire texture
        m_commandList->CopyResource(dstResource, srcResource);
    }
    
    // Restore resource states
    barriers[0].Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
    barriers[0].Transition.StateAfter = dx12Src->GetState();
    barriers[1].Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barriers[1].Transition.StateAfter = dx12Dst->GetState();
    m_commandList->ResourceBarrier(2, barriers);
}

void DirectX12CommandBuffer::CopyBufferToTexture(IBuffer* src, ITexture* dst, size_t bufferOffset, uint32_t mipLevel) {
    auto* dx12Buffer = dynamic_cast<DirectX12Buffer*>(src);
    auto* dx12Texture = dynamic_cast<DirectX12Texture*>(dst);
    if (!dx12Buffer || !dx12Texture) return;
    
    ID3D12Resource* bufferResource = dx12Buffer->GetResource();
    ID3D12Resource* textureResource = dx12Texture->GetResource();
    if (!bufferResource || !textureResource) return;
    
    const TextureDesc& desc = dx12Texture->GetDesc();
    
    // Transition texture to copy dest state
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = textureResource;
    barrier.Transition.Subresource = mipLevel;
    barrier.Transition.StateBefore = dx12Texture->GetState();
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
    m_commandList->ResourceBarrier(1, &barrier);
    
    // Calculate row pitch and depth pitch
    DXGI_FORMAT dxgiFormat = ToDXGIFormat(desc.format);
    uint32_t bytesPerPixel = GetFormatBytesPerPixel(desc.format);
    uint32_t rowPitch = desc.width * bytesPerPixel;
    uint32_t depthPitch = rowPitch * desc.height;
    
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
    footprint.Footprint.Format = dxgiFormat;
    footprint.Footprint.Width = desc.width;
    footprint.Footprint.Height = desc.height;
    footprint.Footprint.Depth = desc.depth;
    footprint.Footprint.RowPitch = rowPitch;
    footprint.Offset = bufferOffset;
    
    D3D12_TEXTURE_COPY_LOCATION srcLocation = {};
    srcLocation.pResource = bufferResource;
    srcLocation.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    srcLocation.PlacedFootprint = footprint;
    
    D3D12_TEXTURE_COPY_LOCATION dstLocation = {};
    dstLocation.pResource = textureResource;
    dstLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dstLocation.SubresourceIndex = mipLevel;
    
    m_commandList->CopyTextureRegion(&dstLocation, 0, 0, 0, &srcLocation, nullptr);
    
    // Restore texture state
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = dx12Texture->GetState();
    m_commandList->ResourceBarrier(1, &barrier);
}

void DirectX12CommandBuffer::CopyTextureToBuffer(ITexture* src, IBuffer* dst, size_t bufferOffset, uint32_t mipLevel) {
    auto* dx12Texture = dynamic_cast<DirectX12Texture*>(src);
    auto* dx12Buffer = dynamic_cast<DirectX12Buffer*>(dst);
    if (!dx12Texture || !dx12Buffer) return;
    
    ID3D12Resource* textureResource = dx12Texture->GetResource();
    ID3D12Resource* bufferResource = dx12Buffer->GetResource();
    if (!textureResource || !bufferResource) return;
    
    const TextureDesc& desc = dx12Texture->GetDesc();
    
    // Transition texture to copy source state
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = textureResource;
    barrier.Transition.Subresource = mipLevel;
    barrier.Transition.StateBefore = dx12Texture->GetState();
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    m_commandList->ResourceBarrier(1, &barrier);
    
    // Calculate row pitch and depth pitch
    DXGI_FORMAT dxgiFormat = ToDXGIFormat(desc.format);
    uint32_t bytesPerPixel = GetFormatBytesPerPixel(desc.format);
    uint32_t rowPitch = desc.width * bytesPerPixel;
    uint32_t depthPitch = rowPitch * desc.height;
    
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
    footprint.Footprint.Format = dxgiFormat;
    footprint.Footprint.Width = desc.width;
    footprint.Footprint.Height = desc.height;
    footprint.Footprint.Depth = desc.depth;
    footprint.Footprint.RowPitch = rowPitch;
    footprint.Offset = bufferOffset;
    
    D3D12_TEXTURE_COPY_LOCATION srcLocation = {};
    srcLocation.pResource = textureResource;
    srcLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    srcLocation.SubresourceIndex = mipLevel;
    
    D3D12_TEXTURE_COPY_LOCATION dstLocation = {};
    dstLocation.pResource = bufferResource;
    dstLocation.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dstLocation.PlacedFootprint = footprint;
    
    m_commandList->CopyTextureRegion(&dstLocation, 0, 0, 0, &srcLocation, nullptr);
    
    // Restore texture state
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
    barrier.Transition.StateAfter = dx12Texture->GetState();
    m_commandList->ResourceBarrier(1, &barrier);
}

void DirectX12CommandBuffer::Barrier() {
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    m_commandList->ResourceBarrier(1, &barrier);
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
