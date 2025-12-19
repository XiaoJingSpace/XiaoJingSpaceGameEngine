#pragma once

#include "Asset.h"
#include "AnimationClip.h"
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>

namespace Engine {
namespace Asset {

// Forward declarations
class PlayableTrack;
class PlayableDirector;

/**
 * @brief Timeline signal (for signal tracks)
 */
struct TimelineSignal {
    std::string name;
    double time;
    std::string payload;  // JSON or custom data
};

/**
 * @brief Timeline track base class
 */
class PlayableTrack {
public:
    virtual ~PlayableTrack() = default;
    
    std::string name;
    double startTime = 0.0;
    double duration = 1.0;
    bool muted = false;
    bool locked = false;
    
    /**
     * @brief Evaluate track at given time
     * @param time Timeline time
     * @param director PlayableDirector evaluating this track
     */
    virtual void Evaluate(double time, class PlayableDirector* director) {}
};

/**
 * @brief Animation track for Timeline
 */
class AnimationTrack : public PlayableTrack {
public:
    AnimationTrack() {
        name = "Animation Track";
    }
    
    std::shared_ptr<AnimationClip> animationClip;
    double timeScale = 1.0;
    double timeOffset = 0.0;
    
    // Bound GameObject for animation
    void* boundGameObject = nullptr;  // GameObject* as void*
    
    void Evaluate(double time, class PlayableDirector* director) override;
};

/**
 * @brief Signal track for Timeline
 */
class SignalTrack : public PlayableTrack {
public:
    SignalTrack() {
        name = "Signal Track";
    }
    
    std::vector<TimelineSignal> signals;
    
    void Evaluate(double time, class PlayableDirector* director) override;
    
    void AddSignal(const TimelineSignal& signal);
    void RemoveSignal(const std::string& signalName);
};

/**
 * @brief Unity-style Timeline asset
 * 
 * Contains tracks and clips for cinematic sequences
 */
class TimelineAsset : public Asset {
public:
    TimelineAsset();
    ~TimelineAsset() override;

    // Track management
    void AddTrack(std::shared_ptr<PlayableTrack> track);
    void RemoveTrack(std::shared_ptr<PlayableTrack> track);
    const std::vector<std::shared_ptr<PlayableTrack>>& GetTracks() const { return m_tracks; }

    // Timeline properties
    double GetDuration() const { return m_duration; }
    void SetDuration(double duration) { m_duration = duration; }

    double GetFrameRate() const { return m_frameRate; }
    void SetFrameRate(double frameRate) { m_frameRate = frameRate; }

    // Signal management
    void RegisterSignalReceiver(const std::string& signalName, 
                               std::function<void(const TimelineSignal&)> receiver);
    void UnregisterSignalReceiver(const std::string& signalName);
    void EmitSignal(const TimelineSignal& signal);

    // Asset type
    std::string GetAssetType() const override { return "Timeline"; }

private:
    std::vector<std::shared_ptr<PlayableTrack>> m_tracks;
    double m_duration = 10.0;
    double m_frameRate = 60.0;
    
    // Signal receivers
    std::map<std::string, std::vector<std::function<void(const TimelineSignal&)>>> m_signalReceivers;
};

} // namespace Asset
} // namespace Engine
