#pragma once

#include "../../Asset/TimelineAsset.h"
#include "../../Core/Component/Component.h"
#include <memory>

namespace Engine {
namespace Systems {
namespace Animation {

/**
 * @brief Unity-style PlayableDirector component
 * 
 * Plays Timeline assets
 */
class PlayableDirector : public Component {
public:
    PlayableDirector();
    ~PlayableDirector() override;

    // Timeline control
    void Play();
    void Pause();
    void Stop();
    void SetTime(double time);

    // Timeline asset
    void SetTimeline(std::shared_ptr<Asset::TimelineAsset> timeline);
    std::shared_ptr<Asset::TimelineAsset> GetTimeline() const { return m_timeline; }
    
    // Time control
    void SetPlaybackSpeed(double speed) { m_playbackSpeed = speed; }
    double GetPlaybackSpeed() const { return m_playbackSpeed; }
    
    // Loop control
    void SetLoop(bool loop) { m_loop = loop; }
    bool GetLoop() const { return m_loop; }

    // Properties
    double GetTime() const { return m_currentTime; }
    double GetDuration() const;
    bool IsPlaying() const { return m_isPlaying; }
    bool IsPaused() const { return m_isPaused; }

    // Update
    void Update(double deltaTime) override;

private:
    std::shared_ptr<Asset::TimelineAsset> m_timeline;
    double m_currentTime = 0.0;
    bool m_isPlaying = false;
    bool m_isPaused = false;
    double m_playbackSpeed = 1.0;
    bool m_loop = false;

    void UpdateTimeline(double deltaTime);
    void EvaluateTimeline(double time);
};

} // namespace Animation
} // namespace Systems
} // namespace Engine
