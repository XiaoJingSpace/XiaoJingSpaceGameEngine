#include "VulkanCommandBuffer.h"
#include "VulkanRenderAPI.h"
#include "VulkanUtils.h"
#include "VulkanRenderTarget.h"
#include "VulkanPipelineState.h"
#include "VulkanDescriptorSet.h"
#include "VulkanBuffer.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace Vulkan {

VulkanCommandBuffer::VulkanCommandBuffer(VulkanRenderAPI* api, bool primary)
    : m_api(api)
    , m_commandBuffer(VK_NULL_HANDLE)
    , m_pool(api->GetCommandPool())
    , m_primary(primary)
    , m_recording(false)
{
    AllocateCommandBuffer();
}

VulkanCommandBuffer::~VulkanCommandBuffer() {
    FreeCommandBuffer();
}

void VulkanCommandBuffer::AllocateCommandBuffer() {
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = m_pool;
    allocInfo.level = m_primary ? VK_COMMAND_BUFFER_LEVEL_PRIMARY : VK_COMMAND_BUFFER_LEVEL_SECONDARY;
    allocInfo.commandBufferCount = 1;
    
    if (vkAllocateCommandBuffers(m_api->GetDevice(), &allocInfo, &m_commandBuffer) != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate command buffer!");
    }
}

void VulkanCommandBuffer::FreeCommandBuffer() {
    if (m_commandBuffer != VK_NULL_HANDLE && m_pool != VK_NULL_HANDLE) {
        vkFreeCommandBuffers(m_api->GetDevice(), m_pool, 1, &m_commandBuffer);
        m_commandBuffer = VK_NULL_HANDLE;
    }
}

void VulkanCommandBuffer::Begin() {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    
    if (vkBeginCommandBuffer(m_commandBuffer, &beginInfo) != VK_SUCCESS) {
        throw std::runtime_error("Failed to begin recording command buffer!");
    }
    
    m_recording = true;
}

void VulkanCommandBuffer::End() {
    if (vkEndCommandBuffer(m_commandBuffer) != VK_SUCCESS) {
        throw std::runtime_error("Failed to record command buffer!");
    }
    
    m_recording = false;
}

void VulkanCommandBuffer::Reset() {
    vkResetCommandBuffer(m_commandBuffer, 0);
    m_recording = false;
}

void VulkanCommandBuffer::SetRenderTarget(IRenderTarget* target) {
    auto* vkTarget = dynamic_cast<VulkanRenderTarget*>(target);
    if (!vkTarget) return;
    
    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = vkTarget->GetRenderPass();
    renderPassInfo.framebuffer = vkTarget->GetFramebuffer();
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = {vkTarget->GetWidth(), vkTarget->GetHeight()};
    
    VkClearValue clearColor = {{{0.0f, 0.0f, 0.0f, 1.0f}}};
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearColor;
    
    vkCmdBeginRenderPass(m_commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
}

void VulkanCommandBuffer::SetRenderTargets(uint32_t count, IRenderTarget** targets) {
    if (count > 0) {
        SetRenderTarget(targets[0]);
    }
}

void VulkanCommandBuffer::ClearRenderTarget(IRenderTarget* target, ClearFlags flags, const ClearValue& value) {
    // Clear 操作在 BeginRenderPass 中处理
}

void VulkanCommandBuffer::SetViewport(const Viewport& viewport) {
    VkViewport vkViewport{};
    vkViewport.x = viewport.x;
    vkViewport.y = viewport.y;
    vkViewport.width = viewport.width;
    vkViewport.height = viewport.height;
    vkViewport.minDepth = viewport.minDepth;
    vkViewport.maxDepth = viewport.maxDepth;
    
    vkCmdSetViewport(m_commandBuffer, 0, 1, &vkViewport);
}

void VulkanCommandBuffer::SetViewports(uint32_t count, const Viewport* viewports) {
    std::vector<VkViewport> vkViewports(count);
    for (uint32_t i = 0; i < count; i++) {
        vkViewports[i].x = viewports[i].x;
        vkViewports[i].y = viewports[i].y;
        vkViewports[i].width = viewports[i].width;
        vkViewports[i].height = viewports[i].height;
        vkViewports[i].minDepth = viewports[i].minDepth;
        vkViewports[i].maxDepth = viewports[i].maxDepth;
    }
    vkCmdSetViewport(m_commandBuffer, 0, count, vkViewports.data());
}

void VulkanCommandBuffer::SetScissorRect(const ScissorRect& rect) {
    VkRect2D scissor{};
    scissor.offset = {rect.x, rect.y};
    scissor.extent = {rect.width, rect.height};
    
    vkCmdSetScissor(m_commandBuffer, 0, 1, &scissor);
}

void VulkanCommandBuffer::SetScissorRects(uint32_t count, const ScissorRect* rects) {
    std::vector<VkRect2D> vkRects(count);
    for (uint32_t i = 0; i < count; i++) {
        vkRects[i].offset = {rects[i].x, rects[i].y};
        vkRects[i].extent = {rects[i].width, rects[i].height};
    }
    vkCmdSetScissor(m_commandBuffer, 0, count, vkRects.data());
}

void VulkanCommandBuffer::SetPipelineState(IPipelineState* pipeline) {
    auto* vkPipeline = dynamic_cast<VulkanPipelineState*>(pipeline);
    if (!vkPipeline) return;
    
    vkCmdBindPipeline(m_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vkPipeline->GetPipeline());
}

void VulkanCommandBuffer::SetBlendState(const BlendState& state) {
    // Blend state 在 Pipeline 中设置
}

void VulkanCommandBuffer::SetDepthStencilState(const DepthStencilState& state) {
    // Depth stencil state 在 Pipeline 中设置
}

void VulkanCommandBuffer::SetRasterizerState(const RasterizerState& state) {
    // Rasterizer state 在 Pipeline 中设置
}

void VulkanCommandBuffer::SetDescriptorSet(uint32_t index, IDescriptorSet* descriptorSet) {
    auto* vkDescSet = dynamic_cast<VulkanDescriptorSet*>(descriptorSet);
    if (!vkDescSet) return;
    
    VkDescriptorSet vkSet = vkDescSet->GetDescriptorSet();
    vkCmdBindDescriptorSets(m_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                           VK_NULL_HANDLE, index, 1, &vkSet, 0, nullptr);
}

void VulkanCommandBuffer::SetVertexBuffer(uint32_t slot, IBuffer* buffer, size_t offset) {
    auto* vkBuffer = dynamic_cast<VulkanBuffer*>(buffer);
    if (!vkBuffer) return;
    
    VkBuffer vkBuf = vkBuffer->GetBuffer();
    VkDeviceSize vkOffset = offset;
    vkCmdBindVertexBuffers(m_commandBuffer, slot, 1, &vkBuf, &vkOffset);
}

void VulkanCommandBuffer::SetVertexBuffers(uint32_t startSlot, uint32_t count, IBuffer** buffers, const size_t* offsets) {
    std::vector<VkBuffer> vkBuffers(count);
    std::vector<VkDeviceSize> vkOffsets(count);
    
    for (uint32_t i = 0; i < count; i++) {
        auto* vkBuffer = dynamic_cast<VulkanBuffer*>(buffers[i]);
        vkBuffers[i] = vkBuffer ? vkBuffer->GetBuffer() : VK_NULL_HANDLE;
        vkOffsets[i] = offsets ? offsets[i] : 0;
    }
    
    vkCmdBindVertexBuffers(m_commandBuffer, startSlot, count, vkBuffers.data(), vkOffsets.data());
}

void VulkanCommandBuffer::SetIndexBuffer(IBuffer* buffer, size_t offset, bool is32Bit) {
    auto* vkBuffer = dynamic_cast<VulkanBuffer*>(buffer);
    if (!vkBuffer) return;
    
    VkIndexType indexType = is32Bit ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
    vkCmdBindIndexBuffer(m_commandBuffer, vkBuffer->GetBuffer(), offset, indexType);
}

void VulkanCommandBuffer::Draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance) {
    vkCmdDraw(m_commandBuffer, vertexCount, instanceCount, firstVertex, firstInstance);
}

void VulkanCommandBuffer::DrawIndexed(uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance) {
    vkCmdDrawIndexed(m_commandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}

void VulkanCommandBuffer::DrawIndirect(IBuffer* buffer, size_t offset, uint32_t drawCount) {
    auto* vkBuffer = dynamic_cast<VulkanBuffer*>(buffer);
    if (!vkBuffer) return;
    
    vkCmdDrawIndirect(m_commandBuffer, vkBuffer->GetBuffer(), offset, drawCount, sizeof(VkDrawIndirectCommand));
}

void VulkanCommandBuffer::Dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    vkCmdDispatch(m_commandBuffer, groupCountX, groupCountY, groupCountZ);
}

void VulkanCommandBuffer::DispatchIndirect(IBuffer* buffer, size_t offset) {
    auto* vkBuffer = dynamic_cast<VulkanBuffer*>(buffer);
    if (!vkBuffer) return;
    
    vkCmdDispatchIndirect(m_commandBuffer, vkBuffer->GetBuffer(), offset);
}

void VulkanCommandBuffer::CopyBuffer(IBuffer* src, IBuffer* dst, size_t srcOffset, size_t dstOffset, size_t size) {
    auto* vkSrc = dynamic_cast<VulkanBuffer*>(src);
    auto* vkDst = dynamic_cast<VulkanBuffer*>(dst);
    if (!vkSrc || !vkDst) return;
    
    VkBufferCopy copyRegion{};
    copyRegion.srcOffset = srcOffset;
    copyRegion.dstOffset = dstOffset;
    copyRegion.size = size;
    
    vkCmdCopyBuffer(m_commandBuffer, vkSrc->GetBuffer(), vkDst->GetBuffer(), 1, &copyRegion);
}

void VulkanCommandBuffer::CopyTexture(ITexture* src, ITexture* dst, const uint32_t* srcOffset, const uint32_t* dstOffset, const uint32_t* extent) {
    // TODO: 实现纹理复制
}

void VulkanCommandBuffer::CopyBufferToTexture(IBuffer* src, ITexture* dst, size_t bufferOffset, uint32_t mipLevel) {
    // TODO: 实现缓冲区到纹理复制
}

void VulkanCommandBuffer::CopyTextureToBuffer(ITexture* src, IBuffer* dst, size_t bufferOffset, uint32_t mipLevel) {
    // TODO: 实现纹理到缓冲区复制
}

void VulkanCommandBuffer::Barrier() {
    VkMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    barrier.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;
    
    vkCmdPipelineBarrier(m_commandBuffer,
                         VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                         VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                         0, 1, &barrier, 0, nullptr, 0, nullptr);
}

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
