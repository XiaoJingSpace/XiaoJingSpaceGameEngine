#include "RenderSystem.h"
#include "MeshRenderer.h"
#include "Camera.h"
#include "LightingSystem.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "../../Application/Application.h"
#include "../../Renderer/RenderAPI.h"
#include "../../Asset/MeshAsset.h"
#include "../../Asset/Material.h"
#include "../../Asset/ShaderAsset.h"
#include "../../Core/Log.h"
#include <algorithm>
#include <map>
#include <memory>

namespace Engine {
namespace Systems {
namespace Rendering {

RenderSystem::RenderSystem() {
}

RenderSystem::~RenderSystem() {
}

void RenderSystem::OnRegister(ECS::World* world) {
    System::OnRegister(world);
    m_world = world;
    
    // Get RenderAPI from Application
    try {
        auto& app = Application::Get();
        m_renderAPI = app.GetRenderAPI();
    } catch (...) {
        m_renderAPI = nullptr;
    }
    
    // Find LightingSystem in the world
    if (m_world) {
        // Get all systems and find LightingSystem
        // Note: This is a simplified approach - in a full ECS, we'd have a system registry
        m_lightingSystem = nullptr; // Will be set when LightingSystem is registered
    }
}

void RenderSystem::OnUnregister() {
    m_world = nullptr;
    m_renderAPI = nullptr;
    m_lightingSystem = nullptr;
    System::OnUnregister();
}

void RenderSystem::Update(double deltaTime) {
    // Rendering happens in Render() method, not Update()
}

void RenderSystem::Render() {
    Render(nullptr); // Render to default swap chain
}

void RenderSystem::Render(Renderer::IRenderTarget* renderTarget) {
    if (!m_world || !m_renderAPI) {
        return;
    }
    
    // Get active camera
    Camera* camera = GetActiveCamera();
    if (!camera) {
        return; // No camera to render from
    }
    
    // Store current render target
    Renderer::IRenderTarget* previousRenderTarget = nullptr;
    
    // If a specific render target is provided, we need to set it
    // Note: In a full implementation, we'd save/restore the current render target
    // For now, CollectRenderables will use the render target set in the command buffer
    
    // Collect and render all mesh renderers
    CollectRenderables(renderTarget);
}

void RenderSystem::CollectRenderables(Renderer::IRenderTarget* renderTarget) {
    if (!m_world) {
        return;
    }
    
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return;
    }
    
    Camera* camera = GetActiveCamera();
    if (!camera) {
        return;
    }
    
    // Collect all MeshRenderer components
    const auto& allGameObjects = scene->GetAllGameObjects();
    for (auto* gameObject : allGameObjects) {
        if (!gameObject || !gameObject->IsActive()) {
            continue;
        }
        
        auto* meshRenderer = gameObject->GetComponent<MeshRenderer>();
        if (meshRenderer && meshRenderer->GetEnabled()) {
            RenderMeshRenderer(meshRenderer, camera, renderTarget);
        }
    }
}

void RenderSystem::RenderMeshRenderer(MeshRenderer* renderer, Camera* camera, Renderer::IRenderTarget* renderTarget) {
    if (!renderer || !camera || !m_renderAPI) {
        return;
    }
    
    // 1. Get mesh from MeshRenderer
    Asset::MeshAsset* mesh = renderer->GetMesh();
    if (!mesh || mesh->GetVertexCount() == 0) {
        return;  // No mesh data
    }
    
    // 2. Get material from MeshRenderer
    Asset::Material* material = renderer->GetMaterial();
    if (!material || !material->shader()) {
        return;  // No material or shader
    }
    
    // 3. Get transform from GameObject
    GameObject* gameObject = renderer->GetGameObject();
    if (!gameObject) {
        return;
    }
    
    Transform* transform = gameObject->GetTransform();
    if (!transform) {
        return;
    }
    
    // Get model matrix from transform
    Math::Matrix4d modelMatrix = transform->GetLocalToWorldMatrix();
    
    // 4. Set up pipeline state (shader, blend, depth, rasterizer)
    // Get shader from material
    Asset::ShaderAsset* shaderAsset = material->shader();
    if (!shaderAsset) {
        return;
    }
    
    // Get shader variant based on material keywords
    std::vector<std::string> keywords;
    const auto& enabledKeywords = material->GetShaderKeywords();
    keywords.assign(enabledKeywords.begin(), enabledKeywords.end());
    
    auto shaderVariant = shaderAsset->GetVariant(keywords);
    if (!shaderVariant) {
        Core::Log::Warning("RenderSystem::RenderMeshRenderer: Failed to get shader variant");
        return;
    }
    
    // Find shader pass (use first pass for now, should select based on LightMode tag)
    const auto& subShaders = shaderAsset->GetSubShaders();
    if (subShaders.empty() || subShaders[0].passes.empty()) {
        Core::Log::Warning("RenderSystem::RenderMeshRenderer: Shader has no passes");
        return;
    }
    
    const auto& pass = subShaders[0].passes[0];
    
    // Get compiled shader stages from pass
    // Note: In a full implementation, shader stages would be compiled and cached
    // For now, this is a framework - actual shader compilation happens in ShaderAsset::GetVariant
    Renderer::IShader* vertexShader = nullptr;  // Would get from compiled pass
    Renderer::IShader* fragmentShader = nullptr;  // Would get from compiled pass
    
    // Set render state from material and pass
    Renderer::BlendState blendState;
    switch (material->GetBlendMode()) {
        case Asset::Material::BlendMode::Opaque:
            blendState.enable = false;
            break;
        case Asset::Material::BlendMode::Transparent:
            blendState.enable = true;
            blendState.srcColor = Renderer::BlendFactor::SrcAlpha;
            blendState.dstColor = Renderer::BlendFactor::OneMinusSrcAlpha;
            blendState.srcAlpha = Renderer::BlendFactor::One;
            blendState.dstAlpha = Renderer::BlendFactor::OneMinusSrcAlpha;
            break;
        case Asset::Material::BlendMode::Additive:
            blendState.enable = true;
            blendState.srcColor = Renderer::BlendFactor::SrcAlpha;
            blendState.dstColor = Renderer::BlendFactor::One;
            break;
        default:
            blendState.enable = false;
            break;
    }
    
    Renderer::DepthStencilState depthState;
    depthState.depthTest = pass.renderState.depthTest;
    depthState.depthWrite = pass.renderState.depthWrite;
    depthState.depthCompare = pass.renderState.depthCompare;
    
    Renderer::RasterizerState rasterizerState;
    rasterizerState.cullMode = material->GetCullMode();
    rasterizerState.polygonMode = Renderer::PolygonMode::Fill;
    rasterizerState.frontFaceCCW = true;
    
    // Create pipeline state (would be cached in production)
    // Note: Requires compiled shader objects - for now this is a framework
    if (!vertexShader || !fragmentShader) {
        Core::Log::Warning("RenderSystem::RenderMeshRenderer: Shader compilation required");
        return;  // Shader compilation not yet implemented
    }
    
    auto pipelineState = m_renderAPI->CreatePipelineState(
        vertexShader,
        fragmentShader,
        blendState,
        depthState,
        rasterizerState
    );
    if (!pipelineState) {
        Core::Log::Warning("RenderSystem::RenderMeshRenderer: Failed to create pipeline state");
        return;
    }
    
    // Get command buffer for rendering
    // Note: In a full implementation, command buffers would be managed per frame
    auto commandBuffer = m_renderAPI->CreateCommandBuffer(true);
    if (!commandBuffer) {
        return;
    }
    
    commandBuffer->Begin();
    
    // Set render target if provided
    if (renderTarget) {
        commandBuffer->SetRenderTarget(renderTarget);
        
        // Clear render target
        Renderer::ClearValue clearValue;
        clearValue.color[0] = 0.2f;
        clearValue.color[1] = 0.2f;
        clearValue.color[2] = 0.2f;
        clearValue.color[3] = 1.0f;
        clearValue.depth = 1.0f;
        clearValue.stencil = 0;
        commandBuffer->ClearRenderTarget(renderTarget, 
                                         Renderer::ClearFlags::Color | Renderer::ClearFlags::Depth, 
                                         clearValue);
    }
    
    // Set pipeline state
    commandBuffer->SetPipelineState(pipelineState.get());
    
    // 5. Bind lighting uniform buffer
    if (m_lightingSystem && m_lightingSystem->GetLightingBuffer()) {
        // Create descriptor set for lighting
        auto lightingDescriptorSet = m_renderAPI->CreateDescriptorSet();
        if (lightingDescriptorSet) {
            lightingDescriptorSet->SetUniformBuffer(0, m_lightingSystem->GetLightingBuffer());
            lightingDescriptorSet->Update();
            commandBuffer->SetDescriptorSet(0, lightingDescriptorSet.get());
        }
    }
    
    // 6. Set up camera view/projection matrices
    Math::Matrix4d viewMatrix = camera->GetViewMatrix();
    
    // Calculate aspect ratio from camera viewport
    float viewportX, viewportY, viewportWidth, viewportHeight;
    camera->GetViewportRect(viewportX, viewportY, viewportWidth, viewportHeight);
    
    // Get render target dimensions
    uint32_t renderWidth = 1920;  // Default
    uint32_t renderHeight = 1080; // Default
    if (renderTarget) {
        renderWidth = renderTarget->GetWidth();
        renderHeight = renderTarget->GetHeight();
    } else {
        // Get from swap chain or camera viewport
        auto* swapChainRT = m_renderAPI->GetSwapChainRenderTarget(
            Application::Get().GetSwapChainHandle());
        if (swapChainRT) {
            renderWidth = swapChainRT->GetWidth();
            renderHeight = swapChainRT->GetHeight();
        }
    }
    float aspectRatio = static_cast<float>(renderWidth) / static_cast<float>(renderHeight);
    
    Math::Matrix4d projectionMatrix = camera->GetProjectionMatrix(aspectRatio);
    
    // Calculate MVP matrix
    Math::Matrix4d mvpMatrix = projectionMatrix * viewMatrix * modelMatrix;
    
    // Set MVP matrix as uniform (would be set via descriptor set)
    // Note: In a full implementation, this would be set through material properties
    // or a separate uniform buffer for per-object data
    
    // 7. Set up model matrix (already calculated above)
    // Model matrix would be set as a uniform
    
    // 8. Bind vertex/index buffers
    // Create vertex buffer from mesh data if not already created
    // Note: In production, buffers would be cached per mesh
    static std::map<Asset::MeshAsset*, std::shared_ptr<Renderer::IBuffer>> s_vertexBuffers;
    static std::map<Asset::MeshAsset*, std::shared_ptr<Renderer::IBuffer>> s_indexBuffers;
    
    auto& vertexBuffer = s_vertexBuffers[mesh];
    if (!vertexBuffer) {
        // Create vertex buffer
        // Pack vertex data: position (3 floats), normal (3 floats), UV (2 floats)
        const auto& vertices = mesh->GetVertices();
        const auto& normals = mesh->GetNormals();
        const auto& uvs = mesh->GetUVs();
        
        size_t vertexCount = vertices.size();
        if (vertexCount == 0) {
            return;
        }
        
        // Calculate vertex buffer size (position + normal + UV = 8 floats = 32 bytes per vertex)
        size_t vertexBufferSize = vertexCount * 8 * sizeof(float);
        std::vector<float> vertexData;
        vertexData.reserve(vertexCount * 8);
        
        for (size_t i = 0; i < vertexCount; ++i) {
            // Position
            vertexData.push_back(static_cast<float>(vertices[i].x));
            vertexData.push_back(static_cast<float>(vertices[i].y));
            vertexData.push_back(static_cast<float>(vertices[i].z));
            
            // Normal
            if (i < normals.size()) {
                vertexData.push_back(static_cast<float>(normals[i].x));
                vertexData.push_back(static_cast<float>(normals[i].y));
                vertexData.push_back(static_cast<float>(normals[i].z));
            } else {
                vertexData.push_back(0.0f);
                vertexData.push_back(0.0f);
                vertexData.push_back(1.0f);  // Default normal
            }
            
            // UV
            if (i < uvs.size()) {
                vertexData.push_back(static_cast<float>(uvs[i].x));
                vertexData.push_back(static_cast<float>(uvs[i].y));
            } else {
                vertexData.push_back(0.0f);
                vertexData.push_back(0.0f);
            }
        }
        
        Renderer::BufferDesc bufferDesc;
        bufferDesc.type = Renderer::BufferType::Vertex;
        bufferDesc.size = vertexBufferSize;
        bufferDesc.usage = Renderer::BufferUsage::Static;
        bufferDesc.initialData = vertexData.data();
        
        vertexBuffer = m_renderAPI->CreateBuffer(bufferDesc);
    }
    
    auto& indexBuffer = s_indexBuffers[mesh];
    if (!indexBuffer) {
        // Create index buffer
        const auto& indices = mesh->GetIndices();
        if (indices.empty()) {
            return;
        }
        
        size_t indexBufferSize = indices.size() * sizeof(uint32_t);
        
        Renderer::BufferDesc bufferDesc;
        bufferDesc.type = Renderer::BufferType::Index;
        bufferDesc.size = indexBufferSize;
        bufferDesc.usage = Renderer::BufferUsage::Static;
        bufferDesc.initialData = indices.data();
        
        indexBuffer = m_renderAPI->CreateBuffer(bufferDesc);
    }
    
    if (!vertexBuffer || !indexBuffer) {
        return;  // Failed to create buffers
    }
    
    // Bind vertex buffer
    commandBuffer->SetVertexBuffer(0, vertexBuffer.get(), 0);
    
    // Bind index buffer
    commandBuffer->SetIndexBuffer(indexBuffer.get(), 0, true);  // true = 32-bit indices
    
    // 9. Bind textures and samplers
    // Apply material properties to pipeline/descriptor set
    // Note: Material::ApplyToPipeline would handle this
    // For now, this is a framework
    auto materialDescriptorSet = m_renderAPI->CreateDescriptorSet();
    if (materialDescriptorSet) {
        // Apply material properties (textures, uniforms, etc.)
        // material->ApplyToPipeline(pipelineState.get(), materialDescriptorSet.get());
        materialDescriptorSet->Update();
        commandBuffer->SetDescriptorSet(1, materialDescriptorSet.get());
    }
    
    // Set viewport and scissor
    Renderer::Viewport viewport;
    viewport.x = viewportX * renderWidth;
    viewport.y = viewportY * renderHeight;
    viewport.width = viewportWidth * renderWidth;
    viewport.height = viewportHeight * renderHeight;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    commandBuffer->SetViewport(viewport);
    
    Renderer::ScissorRect scissor;
    scissor.x = static_cast<int32_t>(viewport.x);
    scissor.y = static_cast<int32_t>(viewport.y);
    scissor.width = static_cast<uint32_t>(viewport.width);
    scissor.height = static_cast<uint32_t>(viewport.height);
    commandBuffer->SetScissorRect(scissor);
    
    // 10. Submit draw call
    size_t indexCount = mesh->GetIndexCount();
    if (indexCount > 0) {
        commandBuffer->DrawIndexed(static_cast<uint32_t>(indexCount), 1, 0, 0, 0);
    } else {
        // Fallback to non-indexed drawing
        size_t vertexCount = mesh->GetVertexCount();
        commandBuffer->Draw(static_cast<uint32_t>(vertexCount), 1, 0, 0);
    }
    
    commandBuffer->End();
    
    // Submit command buffer
    m_renderAPI->SubmitCommandBuffer(commandBuffer.get());
}

Camera* RenderSystem::GetActiveCamera() const {
    if (!m_world) {
        return nullptr;
    }
    
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return nullptr;
    }
    
    // Find the first active camera
    const auto& allGameObjects = scene->GetAllGameObjects();
    for (auto* gameObject : allGameObjects) {
        if (!gameObject || !gameObject->IsActive()) {
            continue;
        }
        
        auto* camera = gameObject->GetComponent<Camera>();
        if (camera) {
            return camera;
        }
    }
    
    return nullptr;
}

} // namespace Rendering
} // namespace Systems
} // namespace Engine
