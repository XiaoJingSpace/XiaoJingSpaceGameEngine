#pragma once

#include "../RenderAPI.h"
#include <vulkan/vulkan.h>
#include <string>
#include <vector>

namespace Engine {
namespace Renderer {
namespace Vulkan {

/**
 * Vulkan 工具函数
 * 用于格式转换、扩展检查等
 */

// ============================================================================
// 格式转换
// ============================================================================

/**
 * 将 TextureFormat 转换为 VkFormat
 */
VkFormat ToVkFormat(TextureFormat format);

/**
 * 将 TextureType 转换为 VkImageType
 */
VkImageType ToVkImageType(TextureType type);

/**
 * 将 TextureUsage 转换为 VkImageUsageFlags
 */
VkImageUsageFlags ToVkImageUsage(TextureUsage usage);

/**
 * 将 BufferType 转换为 VkBufferUsageFlags
 */
VkBufferUsageFlags ToVkBufferUsage(BufferType type, BufferUsage usage);

/**
 * 将 ShaderStage 转换为 VkShaderStageFlagBits
 */
VkShaderStageFlagBits ToVkShaderStage(ShaderStage stage);

/**
 * 将 CompareOp 转换为 VkCompareOp
 */
VkCompareOp ToVkCompareOp(CompareOp op);

/**
 * 将 BlendFactor 转换为 VkBlendFactor
 */
VkBlendFactor ToVkBlendFactor(BlendFactor factor);

/**
 * 将 BlendOp 转换为 VkBlendOp
 */
VkBlendOp ToVkBlendOp(BlendOp op);

/**
 * 将 CullMode 转换为 VkCullModeFlags
 */
VkCullModeFlags ToVkCullMode(CullMode mode);

/**
 * 将 PolygonMode 转换为 VkPolygonMode
 */
VkPolygonMode ToVkPolygonMode(PolygonMode mode);

/**
 * 将 FilterMode 转换为 VkFilter
 */
VkFilter ToVkFilter(FilterMode mode);

/**
 * 将 WrapMode 转换为 VkSamplerAddressMode
 */
VkSamplerAddressMode ToVkSamplerAddressMode(WrapMode mode);

/**
 * 将 PrimitiveType 转换为 VkPrimitiveTopology
 */
VkPrimitiveTopology ToVkPrimitiveTopology(PrimitiveType type);

// ============================================================================
// 辅助函数
// ============================================================================

/**
 * 检查 Vulkan 错误
 */
bool CheckVkResult(VkResult result, const char* operation);

/**
 * 查找内存类型
 */
uint32_t FindMemoryType(VkPhysicalDevice physicalDevice, uint32_t typeFilter, VkMemoryPropertyFlags properties);

/**
 * 创建 Vulkan 实例
 */
VkInstance CreateInstance(bool enableValidation);

/**
 * 选择物理设备
 */
VkPhysicalDevice SelectPhysicalDevice(VkInstance instance);

/**
 * 创建逻辑设备
 */
VkDevice CreateLogicalDevice(VkPhysicalDevice physicalDevice, bool enableValidation);

/**
 * 创建命令池
 */
VkCommandPool CreateCommandPool(VkDevice device, uint32_t queueFamilyIndex);

/**
 * 创建命令缓冲区
 */
VkCommandBuffer AllocateCommandBuffer(VkDevice device, VkCommandPool pool, bool primary);

/**
 * 开始命令缓冲区录制
 */
void BeginCommandBuffer(VkCommandBuffer cmdBuf, bool oneTimeSubmit = false);

/**
 * 结束命令缓冲区录制
 */
void EndCommandBuffer(VkCommandBuffer cmdBuf);

/**
 * 提交命令缓冲区
 */
void SubmitCommandBuffer(VkQueue queue, VkCommandBuffer cmdBuf, VkSemaphore waitSemaphore = VK_NULL_HANDLE, 
                        VkSemaphore signalSemaphore = VK_NULL_HANDLE, VkFence fence = VK_NULL_HANDLE);

/**
 * 创建图像视图
 */
VkImageView CreateImageView(VkDevice device, VkImage image, VkFormat format, VkImageAspectFlags aspectFlags, 
                           uint32_t mipLevels = 1, uint32_t arrayLayers = 1);

/**
 * 创建缓冲区
 */
VkBuffer CreateBuffer(VkDevice device, VkDeviceSize size, VkBufferUsageFlags usage);

/**
 * 分配并绑定内存
 */
VkDeviceMemory AllocateAndBindBufferMemory(VkDevice device, VkPhysicalDevice physicalDevice, VkBuffer buffer, 
                                          VkMemoryPropertyFlags properties);

/**
 * 创建图像
 */
VkImage CreateImage(VkDevice device, uint32_t width, uint32_t height, uint32_t depth, uint32_t mipLevels, 
                   uint32_t arrayLayers, VkFormat format, VkImageType imageType, VkImageUsageFlags usage);

/**
 * 分配并绑定图像内存
 */
VkDeviceMemory AllocateAndBindImageMemory(VkDevice device, VkPhysicalDevice physicalDevice, VkImage image, 
                                         VkMemoryPropertyFlags properties);

/**
 * 转换图像布局
 */
void TransitionImageLayout(VkCommandBuffer cmdBuf, VkImage image, VkFormat format, VkImageLayout oldLayout, 
                          VkImageLayout newLayout, uint32_t mipLevels = 1, uint32_t arrayLayers = 1);

/**
 * 复制缓冲区到图像
 */
void CopyBufferToImage(VkCommandBuffer cmdBuf, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height, 
                      uint32_t depth = 1);

/**
 * 创建采样器
 */
VkSampler CreateSampler(VkDevice device, const SamplerDesc& desc);

/**
 * 创建描述符集布局
 */
VkDescriptorSetLayout CreateDescriptorSetLayout(VkDevice device, const std::vector<VkDescriptorSetLayoutBinding>& bindings);

/**
 * 创建描述符池
 */
VkDescriptorPool CreateDescriptorPool(VkDevice device, uint32_t maxSets, const std::vector<VkDescriptorPoolSize>& poolSizes);

/**
 * 分配描述符集
 */
VkDescriptorSet AllocateDescriptorSet(VkDevice device, VkDescriptorPool pool, VkDescriptorSetLayout layout);

/**
 * 更新描述符集
 */
void UpdateDescriptorSet(VkDevice device, VkDescriptorSet descriptorSet, uint32_t binding, VkDescriptorType type, 
                        VkBuffer buffer = VK_NULL_HANDLE, VkBufferView bufferView = VK_NULL_HANDLE,
                        VkImageView imageView = VK_NULL_HANDLE, VkSampler sampler = VK_NULL_HANDLE);

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
