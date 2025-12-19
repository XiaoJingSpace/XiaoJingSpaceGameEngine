#include "LightingSystem.h"
#include "Light.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "../../Application/Application.h"
#include "../../Renderer/RenderAPI.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Systems {
namespace Rendering {

LightingSystem::LightingSystem() {
}

LightingSystem::~LightingSystem() {
}

void LightingSystem::OnRegister(ECS::World* world) {
    System::OnRegister(world);
    m_world = world;
    
    // Get RenderAPI from Application
    try {
        auto& app = Application::Get();
        m_renderAPI = app.GetRenderAPI();
    } catch (...) {
        m_renderAPI = nullptr;
    }
    
    // Create lighting uniform buffer
    if (m_renderAPI) {
        Renderer::BufferDesc bufferDesc;
        bufferDesc.type = Renderer::BufferType::Uniform;
        bufferDesc.size = sizeof(LightingData);
        bufferDesc.usage = Renderer::BufferUsage::Dynamic;
        m_lightingBuffer = m_renderAPI->CreateBuffer(bufferDesc);
    }
}

void LightingSystem::OnUnregister() {
    m_lightingBuffer.reset();
    m_world = nullptr;
    m_renderAPI = nullptr;
    System::OnUnregister();
}

void LightingSystem::Update(double deltaTime) {
    // Collect lights and update buffer
    CollectLights();
    UpdateLightingBuffer();
}

void LightingSystem::CollectLights() {
    m_collectedLights.clear();
    m_lightingData.lightCount = 0;
    
    if (!m_world) {
        return;
    }
    
    // Get scene from Application
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return;
    }
    
    // Collect all active lights from scene
    const auto& allGameObjects = scene->GetAllGameObjects();
    for (auto* gameObject : allGameObjects) {
        if (!gameObject || !gameObject->IsActive()) {
            continue;
        }
        
        auto* light = gameObject->GetComponent<Light>();
        if (light && m_lightingData.lightCount < LightingData::MAX_LIGHTS) {
            m_collectedLights.push_back(light);
            ConvertLightToData(light, m_lightingData.lights[m_lightingData.lightCount]);
            m_lightingData.lightCount++;
        }
    }
    
    // Sort lights by type (directional first, then point, then spot)
    // This helps with shader optimization
    std::sort(m_collectedLights.begin(), m_collectedLights.end(),
        [](Light* a, Light* b) {
            return static_cast<int>(a->GetType()) < static_cast<int>(b->GetType());
        });
    
    // Re-convert lights in sorted order
    m_lightingData.lightCount = 0;
    for (auto* light : m_collectedLights) {
        if (m_lightingData.lightCount < LightingData::MAX_LIGHTS) {
            ConvertLightToData(light, m_lightingData.lights[m_lightingData.lightCount]);
            m_lightingData.lightCount++;
        }
    }
}

void LightingSystem::ConvertLightToData(Light* light, LightData& data) {
    if (!light) {
        return;
    }
    
    auto* gameObject = light->GetGameObject();
    if (!gameObject) {
        return;
    }
    
    auto* transform = gameObject->GetTransform();
    if (!transform) {
        return;
    }
    
    // Set light type
    switch (light->GetType()) {
        case Light::LightType::Directional:
            data.type = 0.0f;
            break;
        case Light::LightType::Point:
            data.type = 1.0f;
            break;
        case Light::LightType::Spot:
            data.type = 2.0f;
            break;
    }
    
    // Get transform data
    Math::Vector3d position = transform->GetPosition();
    Math::Vector3d forward = transform->GetForward();
    
    // Set position (for point/spot lights) or direction (for directional)
    if (light->GetType() == Light::LightType::Directional) {
        data.direction[0] = static_cast<float>(-forward.x);
        data.direction[1] = static_cast<float>(-forward.y);
        data.direction[2] = static_cast<float>(-forward.z);
        data.position[0] = 0.0f;
        data.position[1] = 0.0f;
        data.position[2] = 0.0f;
    } else {
        data.position[0] = static_cast<float>(position.x);
        data.position[1] = static_cast<float>(position.y);
        data.position[2] = static_cast<float>(position.z);
        data.direction[0] = static_cast<float>(forward.x);
        data.direction[1] = static_cast<float>(forward.y);
        data.direction[2] = static_cast<float>(forward.z);
    }
    
    // Set color and intensity
    float r, g, b, a;
    light->GetColor(r, g, b, a);
    data.color[0] = r;
    data.color[1] = g;
    data.color[2] = b;
    data.color[3] = a;
    data.intensity = light->GetIntensity();
    
    // Set range (for point/spot lights)
    if (light->GetType() != Light::LightType::Directional) {
        data.range = light->GetRange();
        CalculateAttenuation(data.range, data.attenuation);
    } else {
        data.range = 0.0f;
        data.attenuation[0] = 1.0f;
        data.attenuation[1] = 0.0f;
        data.attenuation[2] = 0.0f;
    }
    
    // Set spot light parameters
    if (light->GetType() == Light::LightType::Spot) {
        float spotAngle = light->GetSpotAngle();
        data.spotAngle = spotAngle;
        // Outer angle is typically 1.5x inner angle
        data.spotOuterAngle = spotAngle * 1.5f;
    } else {
        data.spotAngle = 0.0f;
        data.spotOuterAngle = 0.0f;
    }
}

void LightingSystem::CalculateAttenuation(float range, float attenuation[3]) {
    // Standard Unity-style attenuation calculation
    // Attenuation = 1 / (constant + linear * distance + quadratic * distance^2)
    // We calculate coefficients based on range
    
    // Unity uses: constant = 1, linear = 0.09, quadratic = 0.032 for range = 10
    // For other ranges, we scale linearly
    
    float rangeFactor = range / 10.0f;
    attenuation[0] = 1.0f;  // Constant
    attenuation[1] = 0.09f * rangeFactor;  // Linear
    attenuation[2] = 0.032f * rangeFactor * rangeFactor;  // Quadratic
}

void LightingSystem::UpdateLightingBuffer() {
    if (!m_lightingBuffer) {
        return;
    }
    
    // Update buffer with current lighting data
    m_lightingBuffer->UpdateData(&m_lightingData, 0, sizeof(LightingData));
}

void LightingSystem::SetAmbientColor(float r, float g, float b, float a) {
    m_lightingData.ambientColor[0] = r;
    m_lightingData.ambientColor[1] = g;
    m_lightingData.ambientColor[2] = b;
    m_lightingData.ambientColor[3] = a;
}

} // namespace Rendering
} // namespace Systems
} // namespace Engine
