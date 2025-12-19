#include "TimelineEditor.h"
#include "../../Asset/TimelineAsset.h"
#include <imgui.h>
#include <cstdio>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

TimelineEditor::TimelineEditor() {
}

bool TimelineEditor::Render(Asset::TimelineAsset* timeline, const ImVec2& size) {
    if (!timeline) return false;
    
    bool modified = false;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw time ruler
    float rulerHeight = 30.0f;
    ImVec2 rulerPos = canvasPos;
    ImVec2 rulerSize(canvasSize.x, rulerHeight);
    DrawTimeRuler(rulerPos, rulerSize);
    
    // Draw tracks
    ImVec2 tracksPos(canvasPos.x, canvasPos.y + rulerHeight);
    ImVec2 tracksSize(canvasSize.x, canvasSize.y - rulerHeight);
    DrawTracks(timeline, tracksPos, tracksSize);
    
    // Draw playhead
    DrawPlayhead(canvasPos, canvasSize);
    
    // Handle interaction
    if (HandleClipInteraction(timeline, canvasPos, canvasSize)) {
        modified = true;
    }
    
    // Update cursor position
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x, 
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y));
    
    return modified;
}

void TimelineEditor::DrawTimeRuler(const ImVec2& canvasPos, const ImVec2& canvasSize) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    // Draw background
    ImU32 bgColor = IM_COL32(50, 50, 50, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw time markers
    double timeStep = 1.0;
    double startTime = timeOffset_;
    double endTime = timeOffset_ + timeRange_;
    
    for (double t = startTime; t <= endTime; t += timeStep) {
        float x = static_cast<float>((t - timeOffset_) / timeRange_ * canvasSize.x);
        ImVec2 pos(canvasPos.x + x, canvasPos.y);
        
        // Draw tick mark
        drawList->AddLine(pos, ImVec2(pos.x, pos.y + canvasSize.y), IM_COL32(200, 200, 200, 255), 1.0f);
        
        // Draw time label
        char timeLabel[32];
        snprintf(timeLabel, sizeof(timeLabel), "%.1f", t);
        drawList->AddText(ImVec2(pos.x + 2, pos.y + 2), IM_COL32(255, 255, 255, 255), timeLabel);
    }
}

void TimelineEditor::DrawTracks(Asset::TimelineAsset* timeline, const ImVec2& canvasPos, const ImVec2& canvasSize) {
    if (!timeline) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    float trackHeight = 60.0f;
    
    const auto& tracks = timeline->GetTracks();
    float y = canvasPos.y;
    
    for (size_t i = 0; i < tracks.size(); ++i) {
        const auto& track = tracks[i];
        
        // Draw track background
        ImVec2 trackPos(canvasPos.x, y);
        ImVec2 trackSize(canvasSize.x, trackHeight);
        ImU32 trackBgColor = IM_COL32(40, 40, 40, 255);
        drawList->AddRectFilled(trackPos, ImVec2(trackPos.x + trackSize.x, trackPos.y + trackSize.y), trackBgColor);
        
        // Draw track border
        drawList->AddRect(trackPos, ImVec2(trackPos.x + trackSize.x, trackPos.y + trackSize.y), 
                         IM_COL32(100, 100, 100, 255), 0.0f, 0, 1.0f);
        
        // Draw track name
        drawList->AddText(ImVec2(trackPos.x + 5, trackPos.y + 5), IM_COL32(255, 255, 255, 255), track->name.c_str());
        
        // Draw clips
        const Asset::AnimationTrack* animTrack = dynamic_cast<const Asset::AnimationTrack*>(track.get());
        if (animTrack) {
            float clipStartX = static_cast<float>(track->startTime / timeRange_ * trackSize.x);
            float clipWidth = static_cast<float>(track->duration / timeRange_ * trackSize.x);
            
            ImVec2 clipPos(trackPos.x + clipStartX, trackPos.y + 5);
            ImVec2 clipSize(clipWidth, trackSize.y - 10);
            
            ImU32 clipColor = IM_COL32(80, 120, 200, 255);
            drawList->AddRectFilled(clipPos, ImVec2(clipPos.x + clipSize.x, clipPos.y + clipSize.y), clipColor);
            drawList->AddRect(clipPos, ImVec2(clipPos.x + clipSize.x, clipPos.y + clipSize.y), 
                             IM_COL32(255, 255, 255, 255), 0.0f, 0, 1.0f);
        }
        
        y += trackHeight + 2;
    }
}

void TimelineEditor::DrawPlayhead(const ImVec2& canvasPos, const ImVec2& canvasSize) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    // Calculate playhead position
    float playheadX = static_cast<float>((playbackTime_ - timeOffset_) / timeRange_ * canvasSize.x);
    ImVec2 playheadPos(canvasPos.x + playheadX, canvasPos.y);
    
    // Draw playhead line
    drawList->AddLine(playheadPos, ImVec2(playheadPos.x, playheadPos.y + canvasSize.y), 
                     IM_COL32(255, 0, 0, 255), 2.0f);
    
    // Draw playhead triangle
    ImVec2 triangle[3] = {
        ImVec2(playheadPos.x, playheadPos.y),
        ImVec2(playheadPos.x - 5, playheadPos.y + 10),
        ImVec2(playheadPos.x + 5, playheadPos.y + 10)
    };
    drawList->AddTriangleFilled(triangle[0], triangle[1], triangle[2], IM_COL32(255, 0, 0, 255));
}

bool TimelineEditor::HandleClipInteraction(Asset::TimelineAsset* timeline, const ImVec2& canvasPos, const ImVec2& canvasSize) {
    ImGuiIO& io = ImGui::GetIO();
    bool modified = false;
    
    // Handle mouse interaction with clips
    // Placeholder implementation
    
    return modified;
}

} // namespace UI
} // namespace Engine
