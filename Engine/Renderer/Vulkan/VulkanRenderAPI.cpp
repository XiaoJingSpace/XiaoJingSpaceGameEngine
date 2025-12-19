#include "VulkanRenderAPI.h"
#include "VulkanUtils.h"
#include "VulkanTexture.h"
#include "VulkanBuffer.h"
#include "VulkanShader.h"
#include "VulkanRenderTarget.h"
#include "VulkanPipelineState.h"
#include "VulkanDescriptorSet.h"
#include "VulkanCommandBuffer.h"
#include <iostream>
#include <stdexcept>
#include <set>

namespace Engine {
namespace Renderer {
namespace Vulkan {

VulkanRenderAPI::VulkanRenderAPI()
    : m_initialized(false)
    , m_context(nullptr)
    , m_instance(VK_NULL_HANDLE)
    , m_physicalDevice(VK_NULL_HANDLE)
    , m_device(VK_NULL_HANDLE)
    , m_graphicsQueue(VK_NULL_HANDLE)
    , m_commandPool(VK_NULL_HANDLE)
    , m_graphicsQueueFamily(0)
{
    m_frameStats = {};
}

VulkanRenderAPI::~VulkanRenderAPI() {
    Shutdown();
}

bool VulkanRenderAPI::Initialize(RenderBackend backend, void* context) {
    if (m_initialized) return true;
    
    if (backend != RenderBackend::Vulkan) {
        std::cerr << "VulkanRenderAPI: Invalid backend type" << std::endl;
        return false;
    }
    
    m_context = context;
    
    try {
        CreateInstance();
        SelectPhysicalDevice();
        CreateLogicalDevice();
        CreateCommandPool();
        
        std::cout << "VulkanRenderAPI: Initialized successfully" << std::endl;
        m_initialized = true;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "VulkanRenderAPI: Initialization failed: " << e.what() << std::endl;
        return false;
    }
}

void VulkanRenderAPI::Shutdown() {
    if (!m_initialized) return;
    
    vkDeviceWaitIdle(m_device);
    
    m_swapChains.clear();
    
    if (m_commandPool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(m_device, m_commandPool, nullptr);
        m_commandPool = VK_NULL_HANDLE;
    }
    
    if (m_device != VK_NULL_HANDLE) {
        vkDestroyDevice(m_device, nullptr);
        m_device = VK_NULL_HANDLE;
    }
    
    if (m_instance != VK_NULL_HANDLE) {
        vkDestroyInstance(m_instance, nullptr);
        m_instance = VK_NULL_HANDLE;
    }
    
    m_initialized = false;
}

void VulkanRenderAPI::CreateInstance() {
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "XiaoJingSpaceGameEngine";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "XiaoJing Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;
    
    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    
    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions = nullptr;
    // TODO: 从平台层获取扩展
    
    createInfo.enabledExtensionCount = glfwExtensionCount;
    createInfo.ppEnabledExtensionNames = glfwExtensions;
    
    if (vkCreateInstance(&createInfo, nullptr, &m_instance) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create Vulkan instance!");
    }
}

void VulkanRenderAPI::SelectPhysicalDevice() {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(m_instance, &deviceCount, nullptr);
    
    if (deviceCount == 0) {
        throw std::runtime_error("Failed to find GPUs with Vulkan support!");
    }
    
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(m_instance, &deviceCount, devices.data());
    
    // 选择第一个设备（实际应该根据需求选择最佳设备）
    m_physicalDevice = devices[0];
}

void VulkanRenderAPI::CreateLogicalDevice() {
    // 查询队列族
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(m_physicalDevice, &queueFamilyCount, nullptr);
    
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(m_physicalDevice, &queueFamilyCount, queueFamilies.data());
    
    // 查找图形队列
    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            m_graphicsQueueFamily = i;
            break;
        }
    }
    
    float queuePriority = 1.0f;
    VkDeviceQueueCreateInfo queueCreateInfo{};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = m_graphicsQueueFamily;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;
    
    VkPhysicalDeviceFeatures deviceFeatures{};
    
    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pQueueCreateInfos = &queueCreateInfo;
    createInfo.queueCreateInfoCount = 1;
    createInfo.pEnabledFeatures = &deviceFeatures;
    
    if (vkCreateDevice(m_physicalDevice, &createInfo, nullptr, &m_device) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create logical device!");
    }
    
    vkGetDeviceQueue(m_device, m_graphicsQueueFamily, 0, &m_graphicsQueue);
}

void VulkanRenderAPI::CreateCommandPool() {
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = m_graphicsQueueFamily;
    
    if (vkCreateCommandPool(m_device, &poolInfo, nullptr, &m_commandPool) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create command pool!");
    }
}

void VulkanRenderAPI::BeginFrame() {
    m_frameStats = {};
}

void VulkanRenderAPI::EndFrame() {
    // Vulkan 不需要特殊处理
}

void VulkanRenderAPI::WaitIdle() {
    if (m_device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(m_device);
    }
}

std::unique_ptr<ITexture> VulkanRenderAPI::CreateTexture(const TextureDesc& desc) {
    return std::make_unique<VulkanTexture>(this, desc);
}

std::unique_ptr<IBuffer> VulkanRenderAPI::CreateBuffer(const BufferDesc& desc) {
    return std::make_unique<VulkanBuffer>(this, desc);
}

std::unique_ptr<IShader> VulkanRenderAPI::CreateShader(const ShaderDesc& desc) {
    return std::make_unique<VulkanShader>(this, desc);
}

std::unique_ptr<IRenderTarget> VulkanRenderAPI::CreateRenderTarget(const RenderTargetDesc& desc) {
    return std::make_unique<VulkanRenderTarget>(this, desc);
}

std::unique_ptr<IPipelineState> VulkanRenderAPI::CreatePipelineState(
    IShader* vertexShader,
    IShader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
{
    auto* vkVertexShader = dynamic_cast<VulkanShader*>(vertexShader);
    auto* vkFragmentShader = dynamic_cast<VulkanShader*>(fragmentShader);
    
    return std::make_unique<VulkanPipelineState>(
        this, vkVertexShader, vkFragmentShader,
        blendState, depthStencilState, rasterizerState
    );
}

std::unique_ptr<IDescriptorSet> VulkanRenderAPI::CreateDescriptorSet() {
    return std::make_unique<VulkanDescriptorSet>(this);
}

void* VulkanRenderAPI::CreateSampler(const SamplerDesc& desc) {
    VkSampler sampler = CreateSampler(m_device, desc);
    return reinterpret_cast<void*>(sampler);
}

void VulkanRenderAPI::DestroySampler(void* sampler) {
    if (sampler && m_device != VK_NULL_HANDLE) {
        vkDestroySampler(m_device, reinterpret_cast<VkSampler>(sampler), nullptr);
    }
}

std::unique_ptr<ICommandBuffer> VulkanRenderAPI::CreateCommandBuffer(bool primary) {
    return std::make_unique<VulkanCommandBuffer>(this, primary);
}

void VulkanRenderAPI::SubmitCommandBuffer(ICommandBuffer* commandBuffer, void* waitSemaphore, void* signalSemaphore) {
    if (!commandBuffer) return;
    
    auto* vkCmdBuffer = dynamic_cast<VulkanCommandBuffer*>(commandBuffer);
    if (!vkCmdBuffer || !vkCmdBuffer->IsRecording()) return;
    
    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &vkCmdBuffer->GetHandle();
    
    std::vector<VkSemaphore> waitSemaphores;
    std::vector<VkSemaphore> signalSemaphores;
    
    if (waitSemaphore) {
        waitSemaphores.push_back(reinterpret_cast<VkSemaphore>(waitSemaphore));
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = waitSemaphores.data();
    }
    
    if (signalSemaphore) {
        signalSemaphores.push_back(reinterpret_cast<VkSemaphore>(signalSemaphore));
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = signalSemaphores.data();
    }
    
    vkQueueSubmit(m_graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
}

void* VulkanRenderAPI::CreateSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync) {
    SwapChain swapChain;
    swapChain.width = width;
    swapChain.height = height;
    swapChain.vsync = vsync;
    
    CreateSwapChainInternal(swapChain, windowHandle, width, height, vsync);
    
    void* handle = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(windowHandle));
    m_swapChains[handle] = std::move(swapChain);
    
    return handle;
}

void VulkanRenderAPI::DestroySwapChain(void* swapChain) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end()) {
        SwapChain& sc = it->second;
        if (sc.swapchain != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(m_device, sc.swapchain, nullptr);
        }
        for (auto& imageView : sc.imageViews) {
            vkDestroyImageView(m_device, imageView, nullptr);
        }
        m_swapChains.erase(it);
    }
}

IRenderTarget* VulkanRenderAPI::GetSwapChainRenderTarget(void* swapChain) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end() && !it->second.renderTargets.empty()) {
        return it->second.renderTargets[0].get();
    }
    return nullptr;
}

void VulkanRenderAPI::PresentSwapChain(void* swapChain) {
    // Present 操作需要平台层支持
    // 这里简化处理
}

void VulkanRenderAPI::ResizeSwapChain(void* swapChain, uint32_t width, uint32_t height) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end()) {
        SwapChain& sc = it->second;
        sc.width = width;
        sc.height = height;
        CreateSwapChainInternal(sc, nullptr, width, height, sc.vsync);
    }
}

void VulkanRenderAPI::CreateSwapChainInternal(SwapChain& swapChain, void* windowHandle, uint32_t width, uint32_t height, bool vsync) {
    // 交换链创建需要平台层支持（VK_KHR_surface, VK_KHR_swapchain）
    // 这里简化处理，实际需要查询表面格式、呈现模式等
    // TODO: 完整实现交换链创建
}

std::string VulkanRenderAPI::GetGPUName() const {
    if (m_physicalDevice == VK_NULL_HANDLE) return "Unknown";
    
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);
    return std::string(properties.deviceName);
}

std::string VulkanRenderAPI::GetDriverVersion() const {
    if (m_physicalDevice == VK_NULL_HANDLE) return "Unknown";
    
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);
    return std::to_string(VK_VERSION_MAJOR(properties.driverVersion)) + "." +
           std::to_string(VK_VERSION_MINOR(properties.driverVersion)) + "." +
           std::to_string(VK_VERSION_PATCH(properties.driverVersion));
}

uint32_t VulkanRenderAPI::GetMaxTextureSize() const {
    if (m_physicalDevice == VK_NULL_HANDLE) return 0;
    
    VkPhysicalDeviceLimits limits;
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);
    limits = properties.limits;
    return limits.maxImageDimension2D;
}

uint32_t VulkanRenderAPI::GetMaxUniformBufferSize() const {
    if (m_physicalDevice == VK_NULL_HANDLE) return 0;
    
    VkPhysicalDeviceLimits limits;
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);
    limits = properties.limits;
    return limits.maxUniformBufferRange;
}

IRenderAPI::FrameStats VulkanRenderAPI::GetFrameStats() const {
    return m_frameStats;
}

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
