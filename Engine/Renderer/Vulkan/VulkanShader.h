#pragma once

#include "../RenderAPI.h"
#include <vulkan/vulkan.h>
#include <vector>

namespace Engine {
namespace Renderer {
namespace Vulkan {

class VulkanRenderAPI;

/**
 * Vulkan Shader 实现
 */
class VulkanShader : public IShader {
public:
    VulkanShader(VulkanRenderAPI* api, const ShaderDesc& desc);
    ~VulkanShader() override;

    // IShader interface
    const ShaderDesc& GetDesc() const override { return m_desc; }
    ShaderStage GetStage() const override { return m_desc.stage; }
    void* GetNativeHandle() const override { return reinterpret_cast<void*>(m_module); }
    
    bool IsValid() const override { return m_module != VK_NULL_HANDLE; }

    // Vulkan specific
    VkShaderModule GetModule() const { return m_module; }
    VkShaderStageFlagBits GetStageFlag() const { return m_stageFlag; }
    const std::vector<uint32_t>& GetSPIRV() const { return m_spirv; }

private:
    VulkanRenderAPI* m_api;
    ShaderDesc m_desc;
    VkShaderModule m_module;
    VkShaderStageFlagBits m_stageFlag;
    std::vector<uint32_t> m_spirv;
    
    bool CompileShader();
    void DestroyModule();
};

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
