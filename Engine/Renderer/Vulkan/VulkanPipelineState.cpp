#include "VulkanPipelineState.h"
#include "VulkanRenderAPI.h"
#include "VulkanShader.h"
#include "VulkanUtils.h"
#include <stdexcept>

namespace Engine {
namespace Renderer {
namespace Vulkan {

VulkanPipelineState::VulkanPipelineState(
    VulkanRenderAPI* api,
    VulkanShader* vertexShader,
    VulkanShader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
    : m_api(api)
    , m_pipeline(VK_NULL_HANDLE)
    , m_layout(VK_NULL_HANDLE)
    , m_blendState(blendState)
    , m_depthStencilState(depthStencilState)
    , m_rasterizerState(rasterizerState)
{
    CreatePipelineLayout();
    CreateGraphicsPipeline(vertexShader, fragmentShader);
}

VulkanPipelineState::~VulkanPipelineState() {
    DestroyResources();
}

void VulkanPipelineState::CreatePipelineLayout() {
    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 0;
    pipelineLayoutInfo.pushConstantRangeCount = 0;
    
    if (vkCreatePipelineLayout(m_api->GetDevice(), &pipelineLayoutInfo, nullptr, &m_layout) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create pipeline layout!");
    }
}

void VulkanPipelineState::CreateGraphicsPipeline(
    VulkanShader* vertexShader,
    VulkanShader* fragmentShader)
{
    if (!vertexShader || !fragmentShader) {
        throw std::runtime_error("Invalid shaders for pipeline!");
    }
    
    std::vector<VkPipelineShaderStageCreateInfo> shaderStages;
    
    VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
    vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageInfo.module = vertexShader->GetModule();
    vertShaderStageInfo.pName = "main";
    shaderStages.push_back(vertShaderStageInfo);
    
    VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
    fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageInfo.module = fragmentShader->GetModule();
    fragShaderStageInfo.pName = "main";
    shaderStages.push_back(fragShaderStageInfo);
    
    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 0;
    vertexInputInfo.vertexAttributeDescriptionCount = 0;
    
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    inputAssembly.primitiveRestartEnable = VK_FALSE;
    
    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = 0.0f;  // 动态设置
    viewport.height = 0.0f;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    
    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = {0, 0};  // 动态设置
    
    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;
    
    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = ToVkPolygonMode(m_rasterizerState.polygonMode);
    rasterizer.lineWidth = m_rasterizerState.lineWidth;
    rasterizer.cullMode = ToVkCullMode(m_rasterizerState.cullMode);
    rasterizer.frontFace = m_rasterizerState.frontFaceCCW ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE;
    rasterizer.depthBiasEnable = VK_FALSE;
    
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    
    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = m_blendState.enable ? VK_TRUE : VK_FALSE;
    colorBlendAttachment.srcColorBlendFactor = ToVkBlendFactor(m_blendState.srcColor);
    colorBlendAttachment.dstColorBlendFactor = ToVkBlendFactor(m_blendState.dstColor);
    colorBlendAttachment.colorBlendOp = ToVkBlendOp(m_blendState.colorOp);
    colorBlendAttachment.srcAlphaBlendFactor = ToVkBlendFactor(m_blendState.srcAlpha);
    colorBlendAttachment.dstAlphaBlendFactor = ToVkBlendFactor(m_blendState.dstAlpha);
    colorBlendAttachment.alphaBlendOp = ToVkBlendOp(m_blendState.alphaOp);
    
    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;
    
    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = m_depthStencilState.depthTest ? VK_TRUE : VK_FALSE;
    depthStencil.depthWriteEnable = m_depthStencilState.depthWrite ? VK_TRUE : VK_FALSE;
    depthStencil.depthCompareOp = ToVkCompareOp(m_depthStencilState.depthCompare);
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = m_depthStencilState.stencilTest ? VK_TRUE : VK_FALSE;
    
    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
    pipelineInfo.pStages = shaderStages.data();
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.layout = m_layout;
    pipelineInfo.renderPass = VK_NULL_HANDLE;  // 需要从 RenderTarget 获取
    pipelineInfo.subpass = 0;
    
    if (vkCreateGraphicsPipelines(m_api->GetDevice(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_pipeline) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create graphics pipeline!");
    }
}

void VulkanPipelineState::DestroyResources() {
    VkDevice device = m_api->GetDevice();
    if (m_pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(device, m_pipeline, nullptr);
        m_pipeline = VK_NULL_HANDLE;
    }
    if (m_layout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, m_layout, nullptr);
        m_layout = VK_NULL_HANDLE;
    }
}

} // namespace Vulkan
} // namespace Renderer
} // namespace Engine
