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
 * @brief Lighting System
 * 
 * Collects lights from the scene and prepares lighting data for rendering
 */
class LightingSystem : public ECS::System {
public:
    /**
     * @brief Light data structure for GPU (matches shader layout)
     */
    struct LightData {
        // Light type: 0 = Directional, 1 = Point, 2 = Spot
        float type = 0.0f;
        
        // Position (for point/spot lights) or direction (for directional)
        float position[3] = {0.0f, 0.0f, 0.0f};
        float direction[3] = {0.0f, -1.0f, 0.0f};
        
        // Color and intensity
        float color[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        float intensity = 1.0f;
        
        // Range (for point/spot lights)
        float range = 10.0f;
        
        // Spot light parameters
        float spotAngle = 30.0f;  // Inner angle in degrees
        float spotOuterAngle = 45.0f;  // Outer angle in degrees
        
        // Attenuation (constant, linear, quadratic)
        float attenuation[3] = {1.0f, 0.09f, 0.032f};
        
        // Padding for alignment
        float padding[2] = {0.0f, 0.0f};
    };
    
    /**
     * @brief Lighting data for a frame
     */
    struct LightingData {
        // Ambient light color
        float ambientColor[4] = {0.2f, 0.2f, 0.2f, 1.0f};
        
        // Light count
        uint32_t lightCount = 0;
        
        // Padding
        uint32_t padding[3] = {0, 0, 0};
        
        // Array of lights (max 16 lights)
        static constexpr size_t MAX_LIGHTS = 16;
        LightData lights[MAX_LIGHTS];
    };
    
    LightingSystem();
    ~LightingSystem() override;
    
    void OnRegister(ECS::World* world) override;
    void OnUnregister() override;
    void Update(double deltaTime) override;
    
    /**
     * @brief Collect lights from scene
     */
    void CollectLights();
    
    /**
     * @brief Get lighting data for current frame
     */
    const LightingData& GetLightingData() const { return m_lightingData; }
    
    /**
     * @brief Get uniform buffer for lighting data
     */
    Renderer::IBuffer* GetLightingBuffer() const { return m_lightingBuffer.get(); }
    
    /**
     * @brief Update lighting buffer with current data
     */
    void UpdateLightingBuffer();
    
    /**
     * @brief Set ambient light color
     */
    void SetAmbientColor(float r, float g, float b, float a = 1.0f);

private:
    ECS::World* m_world = nullptr;
    Renderer::IRenderAPI* m_renderAPI = nullptr;
    
    LightingData m_lightingData;
    std::unique_ptr<Renderer::IBuffer> m_lightingBuffer;
    
    // Collected lights from scene
    std::vector<Light*> m_collectedLights;
    
    // Convert Light component to LightData
    void ConvertLightToData(Light* light, LightData& data);
    
    // Calculate attenuation factors
    void CalculateAttenuation(float range, float attenuation[3]);
};

} // namespace Rendering
} // namespace Systems
} // namespace Engine
