#include "PlayableDirector.h"
#include "../../Core/GameObject/GameObject.h"

namespace Engine {
namespace Systems {
namespace Animation {

PlayableDirector::PlayableDirector() {
}

PlayableDirector::~PlayableDirector() {
}

void PlayableDirector::Play() {
    if (m_timeline) {
        m_isPlaying = true;
        m_isPaused = false;
    }
}

void PlayableDirector::Pause() {
    m_isPaused = true;
}

void PlayableDirector::Stop() {
    m_isPlaying = false;
    m_isPaused = false;
    m_currentTime = 0.0;
}

void PlayableDirector::SetTime(double time) {
    m_currentTime = time;
    if (m_timeline) {
        double duration = m_timeline->GetDuration();
        m_currentTime = std::clamp(m_currentTime, 0.0, duration);
    }
}

void PlayableDirector::SetTimeline(std::shared_ptr<Asset::TimelineAsset> timeline) {
    m_timeline = timeline;
    if (!m_isPlaying) {
        m_currentTime = 0.0;
    }
}

double PlayableDirector::GetDuration() const {
    if (m_timeline) {
        return m_timeline->GetDuration();
    }
    return 0.0;
}

void PlayableDirector::Update(double deltaTime) {
    if (!m_isPlaying || m_isPaused || !m_timeline) {
        return;
    }

    UpdateTimeline(deltaTime);
    EvaluateTimeline(m_currentTime);
}

void PlayableDirector::UpdateTimeline(double deltaTime) {
    m_currentTime += deltaTime * m_playbackSpeed;
    
    double duration = GetDuration();
    if (m_currentTime >= duration) {
        if (m_loop) {
            // Loop: wrap time
            m_currentTime = std::fmod(m_currentTime, duration);
        } else {
            // Stop at end
            m_currentTime = duration;
            Stop();
        }
    } else if (m_currentTime < 0.0) {
        if (m_loop) {
            // Loop backwards
            m_currentTime = duration + std::fmod(m_currentTime, duration);
        } else {
            m_currentTime = 0.0;
        }
    }
}

void PlayableDirector::EvaluateTimeline(double time) {
    if (!m_timeline) {
        return;
    }

    // Evaluate all tracks at current time
    for (const auto& track : m_timeline->GetTracks()) {
        // Check if track is active at this time
        if (time >= track->startTime && time <= track->startTime + track->duration) {
            // Let track evaluate itself
            track->Evaluate(time, this);
        }
    }
}

} // namespace Animation
} // namespace Systems
} // namespace Engine
