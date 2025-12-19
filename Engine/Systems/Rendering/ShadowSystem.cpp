#include "ShadowSystem.h"
#include "Light.h"
#include "Camera.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "../../Application/Application.h"
#include "../../Renderer/RenderAPI.h"
#include "../../Core/Math/Matrix4d.h"
#include "../../Core/Math/Vector3d.h"
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {
    // Helper functions for matrix creation
    Math::Matrix4d lookAt(const Math::Vector3d& eye, const Math::Vector3d& target, const Math::Vector3d& up) {
        Math::Vector3d f = (target - eye).normalized();
        Math::Vector3d s = Math::Vector3d::cross(f, up).normalized();
        Math::Vector3d u = Math::Vector3d::cross(s, f);
        
        Math::Matrix4d result;
        result.setIdentity();
        result.m[0] = s.x;
        result.m[1] = u.x;
        result.m[2] = -f.x;
        result.m[4] = s.y;
        result.m[5] = u.y;
        result.m[6] = -f.y;
        result.m[8] = s.z;
        result.m[9] = u.z;
        result.m[10] = -f.z;
        result.m[12] = -Math::Vector3d::dot(s, eye);
        result.m[13] = -Math::Vector3d::dot(u, eye);
        result.m[14] = Math::Vector3d::dot(f, eye);
        return result;
    }
    
    Math::Matrix4d orthographic(double left, double right, double bottom, double top, double nearPlane, double farPlane) {
        Math::Matrix4d result;
        result.setZero();
        result.m[0] = 2.0 / (right - left);
        result.m[5] = 2.0 / (top - bottom);
        result.m[10] = -2.0 / (farPlane - nearPlane);
        result.m[12] = -(right + left) / (right - left);
        result.m[13] = -(top + bottom) / (top - bottom);
        result.m[14] = -(farPlane + nearPlane) / (farPlane - nearPlane);
        result.m[15] = 1.0;
        return result;
    }
    
    Math::Matrix4d perspective(double fovY, double aspect, double nearPlane, double farPlane) {
        Math::Matrix4d result;
        result.setZero();
        double f = 1.0 / std::tan(fovY / 2.0);
        result.m[0] = f / aspect;
        result.m[5] = f;
        result.m[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
        result.m[11] = -1.0;
        result.m[14] = (2.0 * farPlane * nearPlane) / (nearPlane - farPlane);
        return result;
    }
}

namespace Engine {
namespace Systems {
namespace Rendering {

ShadowSystem::ShadowSystem() {
}

ShadowSystem::~ShadowSystem() {
}

void ShadowSystem::OnRegister(ECS::World* world) {
    System::OnRegister(world);
    m_world = world;
    
    // Get RenderAPI from Application
    try {
        auto& app = Application::Get();
        m_renderAPI = app.GetRenderAPI();
    } catch (...) {
        m_renderAPI = nullptr;
    }
}

void ShadowSystem::OnUnregister() {
    // Clean up shadow maps
    m_shadowMaps.clear();
    m_csmMaps.clear();
    
    m_world = nullptr;
    m_renderAPI = nullptr;
    System::OnUnregister();
}

void ShadowSystem::Update(double deltaTime) {
    // Shadow maps are rendered in RenderShadowMaps()
    // This is called from the rendering pipeline
}

void ShadowSystem::RenderShadowMaps() {
    if (!m_world || !m_renderAPI) {
        return;
    }
    
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return;
    }
    
    // Collect all shadow-casting lights
    const auto& allGameObjects = scene->GetAllGameObjects();
    std::vector<Light*> shadowCastingLights;
    
    for (auto* gameObject : allGameObjects) {
        if (!gameObject || !gameObject->IsActive()) {
            continue;
        }
        
        auto* light = gameObject->GetComponent<Light>();
        if (light && LightCastsShadows(light)) {
            shadowCastingLights.push_back(light);
        }
    }
    
    // Render shadow maps for each light
    for (auto* light : shadowCastingLights) {
        if (light->GetType() == Light::LightType::Directional) {
            // Render CSM for directional light
            CascadedShadowMap* csm = GetCSM(light);
            if (csm) {
                // Get active camera for CSM calculation
                Camera* camera = nullptr;
                for (auto* obj : allGameObjects) {
                    if (obj && obj->IsActive()) {
                        camera = obj->GetComponent<Camera>();
                        if (camera) {
                            break;
                        }
                    }
                }
                
                if (camera) {
                    // Render each cascade
                    for (size_t i = 0; i < CascadedShadowMap::CASCADE_COUNT; ++i) {
                        RenderCSMCascade(*csm, light, i, camera);
                    }
                }
            }
        } else {
            // Render regular shadow map for point/spot lights
            ShadowMap* shadowMap = GetShadowMap(light);
            if (shadowMap) {
                RenderShadowMapPass(*shadowMap, light);
            }
        }
    }
}

ShadowMap* ShadowSystem::GetShadowMap(Light* light) {
    if (!light) {
        return nullptr;
    }
    
    // Find existing shadow map
    for (auto& pair : m_shadowMaps) {
        if (pair.first == light) {
            return &pair.second;
        }
    }
    
    // Create new shadow map
    return CreateShadowMap(light);
}

CascadedShadowMap* ShadowSystem::GetCSM(Light* light) {
    if (!light || light->GetType() != Light::LightType::Directional) {
        return nullptr;
    }
    
    // Find existing CSM
    for (auto& pair : m_csmMaps) {
        if (pair.first == light) {
            return &pair.second;
        }
    }
    
    // Create new CSM
    return CreateCSM(light);
}

bool ShadowSystem::LightCastsShadows(Light* light) const {
    if (!light) {
        return false;
    }
    
    return light->GetShadows();
}

ShadowMap* ShadowSystem::CreateShadowMap(Light* light) {
    if (!m_renderAPI || !light) {
        return nullptr;
    }
    
    ShadowMap shadowMap;
    shadowMap.resolution = m_shadowMapResolution;
    
    // Create depth-only render target
    Renderer::RenderTargetDesc rtDesc;
    rtDesc.width = shadowMap.resolution;
    rtDesc.height = shadowMap.resolution;
    rtDesc.colorFormat = Renderer::TextureFormat::R8_UNORM;  // Minimal color format
    rtDesc.depthFormat = Renderer::TextureFormat::D32_FLOAT;  // Depth format
    rtDesc.colorBufferCount = 0;  // No color buffers needed
    rtDesc.hasDepthStencil = true;
    
    shadowMap.renderTarget = m_renderAPI->CreateRenderTarget(rtDesc);
    if (!shadowMap.renderTarget) {
        return nullptr;
    }
    
    shadowMap.depthTexture = shadowMap.renderTarget->GetDepthTexture();
    
    // Calculate initial light matrices
    // This will be updated in RenderShadowMaps
    Math::Vector3d sceneCenter(0.0, 0.0, 0.0);
    double sceneRadius = 50.0;  // Default scene radius
    CalculateLightMatrices(light, shadowMap, sceneCenter, sceneRadius);
    
    m_shadowMaps.push_back({light, std::move(shadowMap)});
    return &m_shadowMaps.back().second;
}

CascadedShadowMap* ShadowSystem::CreateCSM(Light* light) {
    if (!m_renderAPI || !light || light->GetType() != Light::LightType::Directional) {
        return nullptr;
    }
    
    CascadedShadowMap csm;
    
    // Create cascades
    for (size_t i = 0; i < CascadedShadowMap::CASCADE_COUNT; ++i) {
        ShadowMap& cascade = csm.cascades[i];
        cascade.resolution = m_shadowMapResolution;
        
        // Create depth-only render target for cascade
        Renderer::RenderTargetDesc rtDesc;
        rtDesc.width = cascade.resolution;
        rtDesc.height = cascade.resolution;
        rtDesc.colorFormat = Renderer::TextureFormat::R8_UNORM;
        rtDesc.depthFormat = Renderer::TextureFormat::D32_FLOAT;
        rtDesc.colorBufferCount = 0;
        rtDesc.hasDepthStencil = true;
        
        cascade.renderTarget = m_renderAPI->CreateRenderTarget(rtDesc);
        if (!cascade.renderTarget) {
            return nullptr;
        }
        
        cascade.depthTexture = cascade.renderTarget->GetDepthTexture();
    }
    
    // Initialize cascade splits (logarithmic distribution)
    for (size_t i = 0; i < CascadedShadowMap::CASCADE_COUNT; ++i) {
        float lambda = 0.5f;  // Blend between linear and logarithmic
        float ratio = static_cast<float>(i + 1) / CascadedShadowMap::CASCADE_COUNT;
        csm.cascadeSplits[i] = lambda * ratio + (1.0f - lambda) * (1.0f - std::pow(2.0f, -ratio));
    }
    
    m_csmMaps.push_back({light, std::move(csm)});
    return &m_csmMaps.back().second;
}

void ShadowSystem::CalculateLightMatrices(Light* light, ShadowMap& shadowMap, 
                                          const Math::Vector3d& sceneCenter, double sceneRadius) {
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
    
    Math::Vector3d lightPosition = transform->GetPosition();
    Math::Vector3d lightDirection = transform->GetForward();
    
    if (light->GetType() == Light::LightType::Directional) {
        // Orthographic projection for directional light
        double size = sceneRadius * 2.0;
        double nearPlane = -sceneRadius;
        double farPlane = sceneRadius;
        
        // Light view matrix (looking at scene center)
        Math::Vector3d target = sceneCenter;
        Math::Vector3d up = Math::Vector3d::up;
        
        // Ensure up is perpendicular to light direction
        if (std::abs(Math::Vector3d::dot(lightDirection, up)) > 0.9) {
            up = Math::Vector3d::right;
        }
        
        shadowMap.lightViewMatrix = lookAt(
            sceneCenter - lightDirection * sceneRadius,
            target,
            up
        );
        
        shadowMap.lightProjectionMatrix = orthographic(
            -size, size,
            -size, size,
            nearPlane, farPlane
        );
    } else if (light->GetType() == Light::LightType::Spot) {
        // Perspective projection for spot light
        float spotAngle = light->GetSpotAngle();
        float range = light->GetRange();
        double fov = spotAngle * M_PI / 180.0;
        double aspect = 1.0;
        double nearPlane = 0.1;
        double farPlane = range;
        
        shadowMap.lightViewMatrix = lookAt(
            lightPosition,
            lightPosition + lightDirection,
            Math::Vector3d::up
        );
        
        shadowMap.lightProjectionMatrix = perspective(
            fov, aspect, nearPlane, farPlane
        );
    } else if (light->GetType() == Light::LightType::Point) {
        // Point lights use cube maps (6 shadow maps)
        // For now, we'll use a single perspective projection
        // Full implementation would render 6 faces
        double fov = M_PI / 2.0;  // 90 degrees
        double aspect = 1.0;
        double nearPlane = 0.1;
        double farPlane = light->GetRange();
        
        shadowMap.lightViewMatrix = Math::Matrix4d::identity();
        shadowMap.lightProjectionMatrix = perspective(
            fov, aspect, nearPlane, farPlane
        );
    }
    
    shadowMap.lightViewProjectionMatrix = shadowMap.lightProjectionMatrix * shadowMap.lightViewMatrix;
}

void ShadowSystem::CalculateCSMMatrices(Light* light, CascadedShadowMap& csm, 
                                        Camera* camera, double nearPlane, double farPlane) {
    if (!light || !camera) {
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
    
    Math::Vector3d lightDirection = transform->GetForward();
    
    // Calculate view frustum corners for each cascade
    for (size_t i = 0; i < CascadedShadowMap::CASCADE_COUNT; ++i) {
        double cascadeNear = nearPlane + (farPlane - nearPlane) * (i == 0 ? 0.0 : csm.cascadeSplits[i - 1]);
        double cascadeFar = nearPlane + (farPlane - nearPlane) * csm.cascadeSplits[i];
        
        // Get camera frustum corners at cascade distances
        // TODO: Calculate actual frustum corners from camera
        // For now, use simplified approach
        
        ShadowMap& cascade = csm.cascades[i];
        
        // Calculate cascade bounds
        double size = (cascadeFar - cascadeNear) * 2.0;
        
        cascade.lightViewMatrix = lookAt(
            Math::Vector3d::zero - lightDirection * size,
            Math::Vector3d::zero,
            Math::Vector3d::up
        );
        
        cascade.lightProjectionMatrix = orthographic(
            -size, size,
            -size, size,
            -size, size
        );
        
        cascade.lightViewProjectionMatrix = cascade.lightProjectionMatrix * cascade.lightViewMatrix;
    }
}

void ShadowSystem::RenderShadowMapPass(ShadowMap& shadowMap, Light* light) {
    if (!shadowMap.renderTarget || !light) {
        return;
    }
    
    // TODO: Full implementation would:
    // 1. Set render target to shadow map
    // 2. Clear depth buffer
    // 3. Set viewport to shadow map resolution
    // 4. Render all shadow-casting objects from light's perspective
    // 5. Use depth-only shader pass
}

void ShadowSystem::RenderCSMCascade(CascadedShadowMap& csm, Light* light, 
                                     size_t cascadeIndex, Camera* camera) {
    if (cascadeIndex >= CascadedShadowMap::CASCADE_COUNT) {
        return;
    }
    
    ShadowMap& cascade = csm.cascades[cascadeIndex];
    
    // TODO: Full implementation would:
    // 1. Calculate CSM matrices for this cascade
    // 2. Set render target to cascade shadow map
    // 3. Clear depth buffer
    // 4. Render shadow-casting objects
}

} // namespace Rendering
} // namespace Systems
} // namespace Engine
