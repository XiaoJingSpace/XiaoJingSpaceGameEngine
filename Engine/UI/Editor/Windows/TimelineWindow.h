#pragma once

#include "../EditorWindow.h"
#include "../../../Asset/TimelineAsset.h"
#include "../../../Systems/Animation/PlayableDirector.h"
#include <memory>
#include <string>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Timeline Window
 * 
 * Unity-style timeline window for editing timeline assets
 * Supports track editing, clip manipulation, and playback control
 */
class TimelineWindow : public EditorWindow {
public:
    TimelineWindow();
    ~TimelineWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Current timeline asset being edited
    std::shared_ptr<Asset::TimelineAsset> currentTimeline_;
    
    // PlayableDirector for preview
    Systems::Animation::PlayableDirector* currentDirector_ = nullptr;
    
    // Playback state
    bool isPlaying_ = false;
    bool isPaused_ = false;
    double playbackTime_ = 0.0;
    double playbackSpeed_ = 1.0;
    
    // Timeline view state
    double timeRange_ = 10.0; // Time range visible
    double timeOffset_ = 0.0; // Time offset for panning
    float zoomLevel_ = 1.0f;
    
    // Selected clips
    std::vector<std::pair<size_t, size_t>> selectedClips_; // (trackIndex, clipIndex)
    
    // UI rendering
    void RenderToolbar();
    void RenderTimeline();
    void RenderTracks();
    void RenderTimeRuler();
    void RenderPlayhead();
    
    // Clip editing
    void DrawClip(const Asset::PlayableTrack& track, size_t trackIndex, const ImVec2& trackPos, const ImVec2& trackSize);
    void HandleClipInteraction();
    void CreateClip(size_t trackIndex, double startTime);
    void DeleteClip(size_t trackIndex, size_t clipIndex);
    void MoveClip(size_t trackIndex, size_t clipIndex, double newStartTime);
    void ResizeClip(size_t trackIndex, size_t clipIndex, double newDuration);
    void SplitClip(size_t trackIndex, size_t clipIndex, double splitTime);
};

} // namespace UI
} // namespace Engine
