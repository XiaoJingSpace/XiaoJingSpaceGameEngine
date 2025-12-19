#pragma once

#include "Asset.h"
#include "../Core/Math/Vector3d.h"
#include "../Core/Math/Quaterniond.h"
#include <string>
#include <vector>
#include <map>

namespace Engine {
namespace Asset {

/**
 * @brief Animation wrap mode
 */
enum class AnimationWrapMode {
    Default,
    Once,
    Loop,
    PingPong,
    ClampForever
};

/**
 * @brief Animation curve for a single property
 */
template<typename T>
struct AnimationCurve {
    struct Keyframe {
        float time;
        T value;
        T inTangent;
        T outTangent;
        int tangentMode;
    };

    std::vector<Keyframe> keys;
    AnimationWrapMode wrapMode = AnimationWrapMode::Default;

    T Evaluate(float time) const {
        if (keys.empty()) return T();
        if (keys.size() == 1) return keys[0].value;

        // Find keyframes
        size_t index = 0;
        for (size_t i = 0; i < keys.size() - 1; ++i) {
            if (time >= keys[i].time && time <= keys[i + 1].time) {
                index = i;
                break;
            }
        }

        if (index >= keys.size() - 1) {
            return keys.back().value;
        }

        // Interpolate
        const Keyframe& k0 = keys[index];
        const Keyframe& k1 = keys[index + 1];

        float t = (time - k0.time) / (k1.time - k0.time);
        // TODO: Implement proper interpolation (linear, bezier, etc.)
        return Lerp(k0.value, k1.value, t);
    }

private:
    T Lerp(const T& a, const T& b, float t) const {
        // Default linear interpolation
        return a + (b - a) * t;
    }
};

/**
 * @brief Unity-style animation clip
 * 
 * Contains animation curves for position, rotation, scale, and other properties
 */
class AnimationClip : public Asset {
public:
    AnimationClip();
    ~AnimationClip() override;

    // Animation properties
    float GetLength() const { return m_length; }
    void SetLength(float length) { m_length = length; }

    float GetFrameRate() const { return m_frameRate; }
    void SetFrameRate(float frameRate) { m_frameRate = frameRate; }

    bool IsLooping() const { return m_isLooping; }
    void SetLooping(bool looping) { m_isLooping = looping; }

    // Animation curves
    AnimationCurve<Math::Vector3d>& GetPositionCurve(const std::string& path);
    AnimationCurve<Math::Quaterniond>& GetRotationCurve(const std::string& path);
    AnimationCurve<Math::Vector3d>& GetScaleCurve(const std::string& path);
    AnimationCurve<float>& GetFloatCurve(const std::string& path, const std::string& propertyName);

    // Get all curve paths (for editor)
    std::vector<std::string> GetAllPositionCurvePaths() const;
    std::vector<std::string> GetAllRotationCurvePaths() const;
    std::vector<std::string> GetAllScaleCurvePaths() const;
    std::vector<std::pair<std::string, std::string>> GetAllFloatCurvePaths() const; // (path, propertyName)

    // Evaluate animation at time
    void Evaluate(float time, const std::string& path, 
                  Math::Vector3d& position, Math::Quaterniond& rotation, Math::Vector3d& scale) const;

    // Asset type
    std::string GetAssetType() const override { return "AnimationClip"; }

private:
    float m_length = 0.0f;
    float m_frameRate = 60.0f;
    bool m_isLooping = false;

    // Animation curves per GameObject path
    std::map<std::string, AnimationCurve<Math::Vector3d>> m_positionCurves;
    std::map<std::string, AnimationCurve<Math::Quaterniond>> m_rotationCurves;
    std::map<std::string, AnimationCurve<Math::Vector3d>> m_scaleCurves;
    std::map<std::string, std::map<std::string, AnimationCurve<float>>> m_floatCurves;
};

} // namespace Asset
} // namespace Engine
