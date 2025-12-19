#pragma once

#include <functional>

namespace Engine {
namespace UI {

/**
 * @brief Editor Toolbar
 * 
 * Unity-style toolbar with Play/Pause/Stop buttons and other controls.
 */
class Toolbar {
public:
    Toolbar();
    ~Toolbar() = default;
    
    /**
     * @brief Render the toolbar
     */
    void Render();
    
    /**
     * @brief Get play state
     */
    bool IsPlaying() const { return isPlaying_; }
    
    /**
     * @brief Get pause state
     */
    bool IsPaused() const { return isPaused_; }
    
    /**
     * @brief Set play state
     */
    void SetPlaying(bool playing) { isPlaying_ = playing; }
    
    /**
     * @brief Set pause state
     */
    void SetPaused(bool paused) { isPaused_ = paused; }
    
private:
    bool isPlaying_ = false;
    bool isPaused_ = false;
    
    // Playback callbacks
    using PlaybackCallback = std::function<void()>;
    PlaybackCallback onPlay_;
    PlaybackCallback onPause_;
    PlaybackCallback onStop_;
    PlaybackCallback onStep_;
    
    /**
     * @brief Render playback controls
     */
    void RenderPlaybackControls();
    
    /**
     * @brief Render layer selector
     */
    void RenderLayerSelector();
    
    /**
     * @brief Render layout selector
     */
    void RenderLayoutSelector();
};

} // namespace UI
} // namespace Engine
