#include "TimelineAsset.h"
#include "../Systems/Animation/PlayableDirector.h"
#include "../Core/GameObject/GameObject.h"
#include "../Core/Transform/Transform.h"
#include <algorithm>

namespace Engine {
namespace Asset {

TimelineAsset::TimelineAsset() {
}

TimelineAsset::~TimelineAsset() {
}

void TimelineAsset::AddTrack(std::shared_ptr<PlayableTrack> track) {
    if (track) {
        m_tracks.push_back(track);
        // Update duration to include new track
        double trackEnd = track->startTime + track->duration;
        if (trackEnd > m_duration) {
            m_duration = trackEnd;
        }
    }
}

void TimelineAsset::RemoveTrack(std::shared_ptr<PlayableTrack> track) {
    auto it = std::find(m_tracks.begin(), m_tracks.end(), track);
    if (it != m_tracks.end()) {
        m_tracks.erase(it);
        // Recalculate duration
        m_duration = 0.0;
        for (const auto& t : m_tracks) {
            double trackEnd = t->startTime + t->duration;
            if (trackEnd > m_duration) {
                m_duration = trackEnd;
            }
        }
    }
}

void TimelineAsset::RegisterSignalReceiver(const std::string& signalName, 
                                          std::function<void(const TimelineSignal&)> receiver) {
    m_signalReceivers[signalName].push_back(receiver);
}

void TimelineAsset::UnregisterSignalReceiver(const std::string& signalName) {
    m_signalReceivers.erase(signalName);
}

void TimelineAsset::EmitSignal(const TimelineSignal& signal) {
    auto it = m_signalReceivers.find(signal.name);
    if (it != m_signalReceivers.end()) {
        for (auto& receiver : it->second) {
            receiver(signal);
        }
    }
}

// AnimationTrack implementation
void AnimationTrack::Evaluate(double time, PlayableDirector* director) {
    if (!animationClip || muted) {
        return;
    }
    
    // Calculate local time within track
    double localTime = (time - startTime) * timeScale + timeOffset;
    
    if (localTime < 0.0 || localTime > animationClip->GetLength()) {
        return;
    }
    
    // Apply animation to bound GameObject
    if (boundGameObject) {
        auto* gameObject = static_cast<Core::GameObject*>(boundGameObject);
        if (gameObject) {
            auto* transform = gameObject->GetTransform();
            if (transform) {
                Math::Vector3d position;
                Math::Quaterniond rotation;
                Math::Vector3d scale;
                
                std::string path = "";
                animationClip->Evaluate(static_cast<float>(localTime), path, position, rotation, scale);
                
                transform->localPosition = position;
                transform->localRotation = rotation;
                transform->localScale = scale;
                transform->UpdateWorldTransform();
            }
        }
    }
}

// SignalTrack implementation
void SignalTrack::Evaluate(double time, PlayableDirector* director) {
    if (muted) {
        return;
    }
    
    // Check if any signals should fire at this time
    for (const auto& signal : signals) {
        if (std::abs(time - signal.time) < 0.016) {  // Within one frame at 60fps
            // Emit signal
            if (director && director->GetTimeline()) {
                director->GetTimeline()->EmitSignal(signal);
            }
        }
    }
}

void SignalTrack::AddSignal(const TimelineSignal& signal) {
    signals.push_back(signal);
    // Sort by time
    std::sort(signals.begin(), signals.end(), 
              [](const TimelineSignal& a, const TimelineSignal& b) {
                  return a.time < b.time;
              });
}

void SignalTrack::RemoveSignal(const std::string& signalName) {
    signals.erase(
        std::remove_if(signals.begin(), signals.end(),
                       [&signalName](const TimelineSignal& s) {
                           return s.name == signalName;
                       }),
        signals.end()
    );
}

} // namespace Asset
} // namespace Engine
