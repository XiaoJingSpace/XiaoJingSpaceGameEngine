#pragma once

#include "../../Asset/TimelineAsset.h"
#include <string>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Timeline Editor Component
 * 
 * Reusable component for editing timeline assets
 * Used by TimelineWindow
 */
class TimelineEditor {
public:
    TimelineEditor();
    ~TimelineEditor() = default;
    
    /**
     * @brief Render timeline editor
     * @param timeline Timeline asset to edit
     * @param size Editor size
     * @return True if timeline was modified
     */
    bool Render(Asset::TimelineAsset* timeline, const ImVec2& size);
    
    /**
     * @brief Set playback time
     */
    void SetPlaybackTime(double time) { playbackTime_ = time; }
    
    /**
     * @brief Get playback time
     */
    double GetPlaybackTime() const { return playbackTime_; }
    
    /**
     * @brief Set time range
     */
    void SetTimeRange(double range) { timeRange_ = range; }
    
    /**
     * @brief Set time offset
     */
    void SetTimeOffset(double offset) { timeOffset_ = offset; }

private:
    // View settings
    double timeRange_ = 10.0;
    double timeOffset_ = 0.0;
    double playbackTime_ = 0.0;
    float zoomLevel_ = 1.0f;
    
    // Selection
    std::vector<std::pair<size_t, size_t>> selectedClips_;
    
    // Helper methods
    void DrawTimeRuler(const ImVec2& canvasPos, const ImVec2& canvasSize);
    void DrawTracks(Asset::TimelineAsset* timeline, const ImVec2& canvasPos, const ImVec2& canvasSize);
    void DrawPlayhead(const ImVec2& canvasPos, const ImVec2& canvasSize);
    bool HandleClipInteraction(Asset::TimelineAsset* timeline, const ImVec2& canvasPos, const ImVec2& canvasSize);
};

} // namespace UI
} // namespace Engine
