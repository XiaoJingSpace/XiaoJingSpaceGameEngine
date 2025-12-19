#include "VulkanShader.h"
#include "VulkanRenderAPI.h"
#include "VulkanUtils.h"
#include <fstream>
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace Vulkan {

VulkanShader::VulkanShader(VulkanRenderAPI* api, const ShaderDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_module(VK_NULL_HANDLE)
    , m_stageFlag(ToVkShaderStage(desc.stage))
{
    CompileShader();
}

VulkanShader::~VulkanShader() {
    DestroyModule();
}

bool VulkanShader::CompileShader() {
    // 假设 source 是 SPIR-V 字节码路径或源码
    // 这里简化处理，实际需要编译 GLSL 到 SPIR-V
    // TODO: 实现 Shader 编译（GLSL -> SPIR-V）
    
    // 临时实现：假设 source 是文件路径
    std::ifstream file(m_desc.source, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        // 如果不是文件，假设是 SPIR-V 数据
        return false;
    }
    
    size_t fileSize = file.tellg();
    m_spirv.resize(fileSize / sizeof(uint32_t));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(m_spirv.data()), fileSize);
    file.close();
    
    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = m_spirv.size() * sizeof(uint32_t);
    createInfo.pCode = m_spirv.data();
    
    if (vkCreateShaderModule(m_api->GetDevice(), &createInfo, nullptr, &m_module) != VK_SUCCESS) {
        return false;
    }
    
    return true;
}

void VulkanShader::DestroyModule() {
    if (m_module != VK_NULL_HANDLE) {
        vkDestroyShaderModule(m_api->GetDevice(), m_module, nullptr);
        m_module = VK_NULL_HANDLE;
    }
}

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
