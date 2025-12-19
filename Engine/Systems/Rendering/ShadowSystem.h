#pragma once

#include "../../Core/ECS/System.h"
#include "../../Core/ECS/World.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Matrix4d.h"
#include "../../Renderer/RenderAPI.h"
#include <vector>
#include <memory>

namespace Engine {
namespace Systems {
namespace Rendering {

// Forward declarations
class Light;
class Camera;

/**
 * @brief Shadow Map for a single light
 */
struct ShadowMap {
    std::unique_ptr<Renderer::IRenderTarget> renderTarget;
    std::unique_ptr<Renderer::ITexture> depthTexture;
    Math::Matrix4d lightViewMatrix;
    Math::Matrix4d lightProjectionMatrix;
    Math::Matrix4d lightViewProjectionMatrix;
    uint32_t resolution = 2048;
    bool isDirty = true;
};

/**
 * @brief Cascaded Shadow Map (CSM) for directional lights
 */
struct CascadedShadowMap {
    static constexpr size_t CASCADE_COUNT = 4;
    ShadowMap cascades[CASCADE_COUNT];
    float cascadeSplits[CASCADE_COUNT];
    Math::Matrix4d lightViewMatrix;
    bool isDirty = true;
};

/**
 * @brief Shadow System
 * 
 * Manages shadow map generation and rendering
 */
class ShadowSystem : public ECS::System {
public:
    ShadowSystem();
    ~ShadowSystem() override;
    
    void OnRegister(ECS::World* world) override;
    void OnUnregister() override;
    void Update(double deltaTime) override;
    
    /**
     * @brief Render shadow maps for all shadow-casting lights
     */
    void RenderShadowMaps();
    
    /**
     * @brief Get shadow map for a light
     */
    ShadowMap* GetShadowMap(Light* light);
    
    /**
     * @brief Get CSM for a directional light
     */
    CascadedShadowMap* GetCSM(Light* light);
    
    /**
     * @brief Check if light casts shadows
     */
    bool LightCastsShadows(Light* light) const;
    
    /**
     * @brief Set shadow map resolution
     */
    void SetShadowMapResolution(uint32_t resolution) { m_shadowMapResolution = resolution; }
    
    /**
     * @brief Get shadow map resolution
     */
    uint32_t GetShadowMapResolution() const { return m_shadowMapResolution; }
    
    /**
     * @brief Set PCF filter size
     */
    void SetPCFFilterSize(uint32_t size) { m_pcfFilterSize = size; }
    
    /**
     * @brief Get PCF filter size
     */
    uint32_t GetPCFFilterSize() const { return m_pcfFilterSize; }
    
    /**
     * @brief Set CSM enabled
     */
    void SetCSMEnabled(bool enabled) { m_csmEnabled = enabled; }
    
    /**
     * @brief Get CSM enabled
     */
    bool GetCSMEnabled() const { return m_csmEnabled; }

private:
    ECS::World* m_world = nullptr;
    Renderer::IRenderAPI* m_renderAPI = nullptr;
    
    uint32_t m_shadowMapResolution = 2048;
    uint32_t m_pcfFilterSize = 3;  // 3x3 PCF
    bool m_csmEnabled = true;
    
    // Shadow maps for point lights and spot lights
    std::vector<std::pair<Light*, ShadowMap>> m_shadowMaps;
    
    // CSM for directional lights
    std::vector<std::pair<Light*, CascadedShadowMap>> m_csmMaps;
    
    // Create shadow map for a light
    ShadowMap* CreateShadowMap(Light* light);
    
    // Create CSM for a directional light
    CascadedShadowMap* CreateCSM(Light* light);
    
    // Calculate light view/projection matrices
    void CalculateLightMatrices(Light* light, ShadowMap& shadowMap, const Math::Vector3d& sceneCenter, double sceneRadius);
    
    // Calculate CSM splits and matrices
    void CalculateCSMMatrices(Light* light, CascadedShadowMap& csm, Camera* camera, double nearPlane, double farPlane);
    
    // Render shadow map pass
    void RenderShadowMapPass(ShadowMap& shadowMap, Light* light);
    
    // Render CSM cascade
    void RenderCSMCascade(CascadedShadowMap& csm, Light* light, size_t cascadeIndex, Camera* camera);
};

} // namespace Rendering
} // namespace Systems
} // namespace Engine
