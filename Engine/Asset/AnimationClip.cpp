#include "AnimationClip.h"

namespace Engine {
namespace Asset {

AnimationClip::AnimationClip() {
}

AnimationClip::~AnimationClip() {
}

AnimationCurve<Math::Vector3d>& AnimationClip::GetPositionCurve(const std::string& path) {
    return m_positionCurves[path];
}

AnimationCurve<Math::Quaterniond>& AnimationClip::GetRotationCurve(const std::string& path) {
    return m_rotationCurves[path];
}

AnimationCurve<Math::Vector3d>& AnimationClip::GetScaleCurve(const std::string& path) {
    return m_scaleCurves[path];
}

AnimationCurve<float>& AnimationClip::GetFloatCurve(const std::string& path, const std::string& propertyName) {
    return m_floatCurves[path][propertyName];
}

void AnimationClip::Evaluate(float time, const std::string& path,
                             Math::Vector3d& position, Math::Quaterniond& rotation, Math::Vector3d& scale) const {
    // Clamp time
    if (m_isLooping) {
        time = std::fmod(time, m_length);
        if (time < 0.0f) time += m_length;
    } else {
        time = std::clamp(time, 0.0f, m_length);
    }

    // Evaluate curves
    auto posIt = m_positionCurves.find(path);
    if (posIt != m_positionCurves.end()) {
        position = posIt->second.Evaluate(time);
    }

    auto rotIt = m_rotationCurves.find(path);
    if (rotIt != m_rotationCurves.end()) {
        rotation = rotIt->second.Evaluate(time);
    }

    auto scaleIt = m_scaleCurves.find(path);
    if (scaleIt != m_scaleCurves.end()) {
        scale = scaleIt->second.Evaluate(time);
    }
}

std::vector<std::string> AnimationClip::GetAllPositionCurvePaths() const {
    std::vector<std::string> paths;
    paths.reserve(m_positionCurves.size());
    for (const auto& [path, curve] : m_positionCurves) {
        paths.push_back(path);
    }
    return paths;
}

std::vector<std::string> AnimationClip::GetAllRotationCurvePaths() const {
    std::vector<std::string> paths;
    paths.reserve(m_rotationCurves.size());
    for (const auto& [path, curve] : m_rotationCurves) {
        paths.push_back(path);
    }
    return paths;
}

std::vector<std::string> AnimationClip::GetAllScaleCurvePaths() const {
    std::vector<std::string> paths;
    paths.reserve(m_scaleCurves.size());
    for (const auto& [path, curve] : m_scaleCurves) {
        paths.push_back(path);
    }
    return paths;
}

std::vector<std::pair<std::string, std::string>> AnimationClip::GetAllFloatCurvePaths() const {
    std::vector<std::pair<std::string, std::string>> paths;
    for (const auto& [path, propertyMap] : m_floatCurves) {
        for (const auto& [propertyName, curve] : propertyMap) {
            paths.push_back({path, propertyName});
        }
    }
    return paths;
}

} // namespace Asset
} // namespace Engine
