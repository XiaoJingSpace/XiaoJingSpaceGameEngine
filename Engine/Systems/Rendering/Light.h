#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector3d.h"

namespace Engine {
namespace Systems {
namespace Rendering {

/**
 * @brief Light Component
 * 
 * Unity-style Light component
 */
class Light : public Core::Component {
public:
    enum class LightType {
        Directional,
        Point,
        Spot
    };
    
    Light();
    ~Light() override;
    
    /**
     * @brief Get light type
     */
    LightType GetType() const { return m_type; }
    
    /**
     * @brief Set light type
     */
    void SetType(LightType type) { m_type = type; }
    
    /**
     * @brief Get color (RGBA)
     */
    void GetColor(float& r, float& g, float& b, float& a) const {
        r = m_colorR; g = m_colorG; b = m_colorB; a = m_colorA;
    }
    
    /**
     * @brief Set color (RGBA)
     */
    void SetColor(float r, float g, float b, float a = 1.0f) {
        m_colorR = r; m_colorG = g; m_colorB = b; m_colorA = a;
    }
    
    /**
     * @brief Get intensity
     */
    float GetIntensity() const { return m_intensity; }
    
    /**
     * @brief Set intensity
     */
    void SetIntensity(float intensity) { m_intensity = std::max(0.0f, intensity); }
    
    /**
     * @brief Get range (for point/spot lights)
     */
    float GetRange() const { return m_range; }
    
    /**
     * @brief Set range
     */
    void SetRange(float range) { m_range = std::max(0.1f, range); }
    
    /**
     * @brief Get spot angle (for spot lights)
     */
    float GetSpotAngle() const { return m_spotAngle; }
    
    /**
     * @brief Set spot angle
     */
    void SetSpotAngle(float angle) { m_spotAngle = std::max(1.0f, std::min(179.0f, angle)); }
    
    /**
     * @brief Get shadow type
     */
    bool GetShadows() const { return m_shadows; }
    
    /**
     * @brief Set shadows enabled
     */
    void SetShadows(bool enabled) { m_shadows = enabled; }

protected:
    void OnCreate() override;
    void OnDestroy() override;

private:
    LightType m_type = LightType::Directional;
    float m_colorR = 1.0f;
    float m_colorG = 1.0f;
    float m_colorB = 1.0f;
    float m_colorA = 1.0f;
    float m_intensity = 1.0f;
    float m_range = 10.0f;
    float m_spotAngle = 30.0f;
    bool m_shadows = false;
};

} // namespace Rendering
} // namespace Systems
} // namespace Engine
