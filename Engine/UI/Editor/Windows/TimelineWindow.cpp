#include "TimelineWindow.h"
#include "../../../Asset/TimelineAsset.h"
#include "../../../Systems/Animation/PlayableDirector.h"
#include "../../SelectionManager.h"
#include <imgui.h>
#include <cstdio>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

TimelineWindow::TimelineWindow() {
    SetTitle("Timeline");
    SetSize(1000, 600);
}

void TimelineWindow::OnEnable() {
    currentTimeline_ = nullptr;
    currentDirector_ = nullptr;
    isPlaying_ = false;
    isPaused_ = false;
    playbackTime_ = 0.0;
    playbackSpeed_ = 1.0;
    selectedClips_.clear();
}

void TimelineWindow::OnDisable() {
    isPlaying_ = false;
    isPaused_ = false;
}

void TimelineWindow::OnGUI() {
    // Check for selected timeline asset
    if (!currentTimeline_) {
        ImGui::Text("No timeline asset selected");
        ImGui::Text("Select a TimelineAsset in the Project panel to edit");
        return;
    }
    
    // Update playback time if playing
    if (isPlaying_ && !isPaused_ && currentDirector_) {
        ImGuiIO& io = ImGui::GetIO();
        playbackTime_ += io.DeltaTime * playbackSpeed_;
        if (playbackTime_ > currentTimeline_->GetDuration()) {
            playbackTime_ = currentTimeline_->GetDuration();
            isPlaying_ = false;
        }
    }
    
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Timeline view
    RenderTimeline();
}

void TimelineWindow::RenderToolbar() {
    // Play/Pause/Stop buttons
    if (ImGui::Button(isPlaying_ ? "Pause" : "Play")) {
        isPlaying_ = !isPlaying_;
        isPaused_ = !isPlaying_;
        if (currentDirector_) {
            if (isPlaying_) {
                // Would start playback
            } else {
                // Would pause playback
            }
        }
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Stop")) {
        isPlaying_ = false;
        isPaused_ = false;
        playbackTime_ = 0.0;
        if (currentDirector_) {
            // Would stop playback
        }
    }
    ImGui::SameLine();
    
    // Time display and scrubbing
    ImGui::Text("Time:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    if (ImGui::DragDouble("##Time", &playbackTime_, 0.01, 0.0, currentTimeline_ ? currentTimeline_->GetDuration() : 10.0)) {
        if (currentDirector_) {
            // Would seek to time
        }
    }
    ImGui::SameLine();
    
    // Speed control
    ImGui::Text("Speed:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::DragFloat("##Speed", &playbackSpeed_, 0.1f, 0.1f, 10.0f);
    
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // Add track button
    if (ImGui::Button("Add Track")) {
        if (currentTimeline_) {
            static int trackType = 0;
            const char* trackTypes[] = { "Animation Track", "Signal Track" };
            if (ImGui::BeginPopupModal("AddTrack", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Combo("Track Type", &trackType, trackTypes, IM_ARRAYSIZE(trackTypes));
                if (ImGui::Button("Create")) {
                    if (trackType == 0) {
                        auto animTrack = std::make_shared<Asset::AnimationTrack>();
                        animTrack->name = "Animation Track " + std::to_string(currentTimeline_->GetTracks().size() + 1);
                        currentTimeline_->AddTrack(animTrack);
                    } else {
                        auto signalTrack = std::make_shared<Asset::SignalTrack>();
                        signalTrack->name = "Signal Track " + std::to_string(currentTimeline_->GetTracks().size() + 1);
                        currentTimeline_->AddTrack(signalTrack);
                    }
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
            if (ImGui::IsItemClicked()) {
                ImGui::OpenPopup("AddTrack");
            }
        }
    }
    
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // Frame rate
    if (currentTimeline_) {
        double frameRate = currentTimeline_->GetFrameRate();
        ImGui::Text("Frame Rate:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(80);
        if (ImGui::DragDouble("##FrameRate", &frameRate, 1.0, 1.0, 120.0)) {
            currentTimeline_->SetFrameRate(frameRate);
        }
    }
}

void TimelineWindow::RenderTimeline() {
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Time ruler (top)
    float rulerHeight = 30.0f;
    ImGui::BeginChild("TimeRuler", ImVec2(contentSize.x, rulerHeight), true);
    RenderTimeRuler();
    ImGui::EndChild();
    
    // Tracks area
    ImGui::BeginChild("Tracks", ImVec2(contentSize.x, contentSize.y - rulerHeight - 5), true);
    RenderTracks();
    ImGui::EndChild();
}

void TimelineWindow::RenderTimeRuler() {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    // Draw time markers
    double timeStep = 1.0; // 1 second intervals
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
    
    // Draw playhead
    RenderPlayhead();
}

void TimelineWindow::RenderTracks() {
    if (!currentTimeline_) return;
    
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    float trackHeight = 60.0f;
    
    const auto& tracks = currentTimeline_->GetTracks();
    
    // Track list with scrolling
    if (ImGui::BeginChild("TracksScroll", contentSize, false, ImGuiWindowFlags_HorizontalScrollbar)) {
        for (size_t i = 0; i < tracks.size(); ++i) {
            const auto& track = tracks[i];
            
            // Track header (left panel)
            ImGui::BeginChild(("TrackHeader" + std::to_string(i)).c_str(), ImVec2(200, trackHeight), true);
            
            // Track name (editable)
            char trackName[256];
            strncpy_s(trackName, track->name.c_str(), sizeof(trackName) - 1);
            trackName[sizeof(trackName) - 1] = '\0';
            if (ImGui::InputText(("##TrackName" + std::to_string(i)).c_str(), trackName, sizeof(trackName))) {
                track->name = trackName;
            }
            
            // Track controls
            ImGui::Checkbox(("Mute##" + std::to_string(i)).c_str(), &track->muted);
            ImGui::SameLine();
            ImGui::Checkbox(("Lock##" + std::to_string(i)).c_str(), &track->locked);
            
            // Context menu
            if (ImGui::BeginPopupContextItem(("TrackContext" + std::to_string(i)).c_str())) {
                if (ImGui::MenuItem("Delete Track")) {
                    currentTimeline_->RemoveTrack(track);
                }
                if (ImGui::MenuItem("Duplicate Track")) {
                    // Would duplicate track
                }
                ImGui::EndPopup();
            }
            
            ImGui::EndChild();
            
            ImGui::SameLine();
            
            // Track content (right panel)
            ImGui::BeginChild(("TrackContent" + std::to_string(i)).c_str(), ImVec2(contentSize.x - 210, trackHeight), true, ImGuiWindowFlags_HorizontalScrollbar);
            ImVec2 trackPos = ImGui::GetCursorScreenPos();
            ImVec2 trackSize = ImGui::GetContentRegionAvail();
            DrawClip(*track, i, trackPos, trackSize);
            HandleClipInteraction();
            ImGui::EndChild();
            
            ImGui::Spacing();
        }
        
        // Empty space for adding tracks
        if (tracks.empty()) {
            ImGui::Text("No tracks. Click 'Add Track' to create one.");
        }
    }
    ImGui::EndChild();
}

void TimelineWindow::RenderPlayhead() {
    if (!currentTimeline_) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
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
    
    // Handle playhead dragging
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mousePos = io.MousePos;
    
    // Check if mouse is over playhead (within 10 pixels horizontally)
    bool isHovered = std::abs(mousePos.x - playheadPos.x) < 10.0f &&
                     mousePos.y >= canvasPos.y && mousePos.y <= canvasPos.y + canvasSize.y;
    
    static bool isDraggingPlayhead = false;
    
    if (isHovered || isDraggingPlayhead) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        
        if (io.MouseClicked[0]) {
            isDraggingPlayhead = true;
        }
    }
    
    if (isDraggingPlayhead && io.MouseDown[0]) {
        // Convert mouse X to time
        float normalizedX = (mousePos.x - canvasPos.x) / canvasSize.x;
        double newTime = timeOffset_ + normalizedX * timeRange_;
        
        // Clamp to timeline bounds
        playbackTime_ = std::clamp(newTime, 0.0, currentTimeline_->GetDuration());
        
        // Update director if available
        if (currentDirector_) {
            // Would seek director to playbackTime_
        }
    } else if (!io.MouseDown[0]) {
        isDraggingPlayhead = false;
    }
}

void TimelineWindow::DrawClip(const Asset::PlayableTrack& track, size_t trackIndex, 
                              const ImVec2& trackPos, const ImVec2& trackSize) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    // Convert time to screen position
    auto TimeToScreenX = [&](double time) -> float {
        double normalizedTime = (time - timeOffset_) / timeRange_;
        return static_cast<float>(trackPos.x + normalizedTime * trackSize.x);
    };
    
    // Draw clip for AnimationTrack
    const Asset::AnimationTrack* animTrack = dynamic_cast<const Asset::AnimationTrack*>(&track);
    if (animTrack) {
        // Calculate clip position and size
        float clipStartX = TimeToScreenX(track.startTime);
        float clipEndX = TimeToScreenX(track.startTime + track.duration);
        float clipWidth = clipEndX - clipStartX;
        
        if (clipWidth > 2.0f && clipEndX > trackPos.x && clipStartX < trackPos.x + trackSize.x) {
            ImVec2 clipPos(clipStartX, trackPos.y + 5);
            ImVec2 clipSize(clipWidth, trackSize.y - 10);
            
            // Clamp to track bounds
            if (clipPos.x < trackPos.x) {
                clipSize.x -= (trackPos.x - clipPos.x);
                clipPos.x = trackPos.x;
            }
            if (clipPos.x + clipSize.x > trackPos.x + trackSize.x) {
                clipSize.x = trackPos.x + trackSize.x - clipPos.x;
            }
            
            // Draw clip rectangle
            bool isSelected = false;
            for (const auto& sel : selectedClips_) {
                if (sel.first == trackIndex) {
                    isSelected = true;
                    break;
                }
            }
            
            ImU32 clipColor = isSelected ? IM_COL32(100, 150, 255, 255) : IM_COL32(80, 120, 200, 255);
            if (track.muted) {
                clipColor = IM_COL32(60, 60, 60, 255);
            }
            
            drawList->AddRectFilled(clipPos, ImVec2(clipPos.x + clipSize.x, clipPos.y + clipSize.y), clipColor, 3.0f);
            drawList->AddRect(clipPos, ImVec2(clipPos.x + clipSize.x, clipPos.y + clipSize.y), 
                             IM_COL32(255, 255, 255, 255), 3.0f, 0, isSelected ? 2.0f : 1.0f);
            
            // Draw clip name
            if (animTrack->animationClip) {
                std::string clipName = animTrack->animationClip->GetName();
                if (clipName.empty()) {
                    clipName = "Animation Clip";
                }
                drawList->AddText(ImVec2(clipPos.x + 5, clipPos.y + 5), IM_COL32(255, 255, 255, 255), clipName.c_str());
            } else {
                drawList->AddText(ImVec2(clipPos.x + 5, clipPos.y + 5), IM_COL32(200, 200, 200, 255), "(No Clip)");
            }
            
            // Draw resize handles for selected clips
            if (isSelected && clipSize.x > 20.0f) {
                // Left handle
                drawList->AddRectFilled(ImVec2(clipPos.x - 2, clipPos.y), 
                                       ImVec2(clipPos.x + 2, clipPos.y + clipSize.y), 
                                       IM_COL32(255, 255, 255, 255));
                // Right handle
                drawList->AddRectFilled(ImVec2(clipPos.x + clipSize.x - 2, clipPos.y), 
                                       ImVec2(clipPos.x + clipSize.x + 2, clipPos.y + clipSize.y), 
                                       IM_COL32(255, 255, 255, 255));
            }
        }
    }
    
    // Draw clip for SignalTrack
    const Asset::SignalTrack* signalTrack = dynamic_cast<const Asset::SignalTrack*>(&track);
    if (signalTrack) {
        for (const auto& signal : signalTrack->signals) {
            float signalX = TimeToScreenX(signal.time);
            if (signalX >= trackPos.x && signalX <= trackPos.x + trackSize.x) {
                // Draw signal marker
                ImVec2 signalPos(signalX, trackPos.y + trackSize.y * 0.5f);
                drawList->AddTriangleFilled(
                    ImVec2(signalPos.x, signalPos.y - 5),
                    ImVec2(signalPos.x - 5, signalPos.y + 5),
                    ImVec2(signalPos.x + 5, signalPos.y + 5),
                    IM_COL32(255, 200, 0, 255)
                );
            }
        }
    }
}

void TimelineWindow::HandleClipInteraction() {
    if (!currentTimeline_) return;
    
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mousePos = io.MousePos;
    
    const auto& tracks = currentTimeline_->GetTracks();
    
    static bool isDraggingClip = false;
    static bool isResizingLeft = false;
    static bool isResizingRight = false;
    static size_t draggedTrackIndex = 0;
    static double dragStartOffset = 0.0;
    
    auto ScreenXToTime = [&](float x, const ImVec2& canvasPos, const ImVec2& canvasSize) -> double {
        float normalizedX = (x - canvasPos.x) / canvasSize.x;
        return timeOffset_ + normalizedX * timeRange_;
    };
    
    // Check for clip clicks, drags, and resize handles
    for (size_t i = 0; i < tracks.size(); ++i) {
        const auto& track = tracks[i];
        const Asset::AnimationTrack* animTrack = dynamic_cast<const Asset::AnimationTrack*>(track.get());
        
        if (animTrack && track->duration > 0.0) {
            ImVec2 canvasPos = ImGui::GetCursorScreenPos();
            ImVec2 canvasSize = ImGui::GetContentRegionAvail();
            
            double clipStart = track->startTime;
            double clipEnd = track->startTime + track->duration;
            double mouseTime = ScreenXToTime(mousePos.x, canvasPos, canvasSize);
            
            // Convert to screen coordinates for hit testing
            auto TimeToScreenX = [&](double time) -> float {
                double normalizedTime = (time - timeOffset_) / timeRange_;
                return static_cast<float>(canvasPos.x + normalizedTime * canvasSize.x);
            };
            
            float clipStartX = TimeToScreenX(clipStart);
            float clipEndX = TimeToScreenX(clipEnd);
            float clipWidth = clipEndX - clipStartX;
            
            bool isSelected = false;
            for (const auto& sel : selectedClips_) {
                if (sel.first == i) {
                    isSelected = true;
                    break;
                }
            }
            
            // Check for resize handles (only for selected clips)
            if (isSelected && clipWidth > 20.0f) {
                float handleWidth = 4.0f;
                float leftHandleStart = clipStartX - handleWidth;
                float leftHandleEnd = clipStartX + handleWidth;
                float rightHandleStart = clipEndX - handleWidth;
                float rightHandleEnd = clipEndX + handleWidth;
                
                // Left resize handle
                if (mousePos.x >= leftHandleStart && mousePos.x <= leftHandleEnd) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
                    if (io.MouseClicked[0]) {
                        isResizingLeft = true;
                        draggedTrackIndex = i;
                    }
                }
                
                // Right resize handle
                if (mousePos.x >= rightHandleStart && mousePos.x <= rightHandleEnd) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
                    if (io.MouseClicked[0]) {
                        isResizingRight = true;
                        draggedTrackIndex = i;
                    }
                }
            }
            
            // Handle resize
            if ((isResizingLeft || isResizingRight) && draggedTrackIndex == i && io.MouseDown[0]) {
                double newTime = ScreenXToTime(mousePos.x, canvasPos, canvasSize);
                if (isResizingLeft) {
                    double newDuration = clipEnd - newTime;
                    if (newDuration > 0.1 && newTime >= 0.0) {
                        MoveClip(i, 0, newTime);
                        ResizeClip(i, 0, newDuration);
                    }
                } else if (isResizingRight) {
                    double newDuration = newTime - clipStart;
                    if (newDuration > 0.1) {
                        ResizeClip(i, 0, newDuration);
                    }
                }
            } else if (!io.MouseDown[0]) {
                isResizingLeft = false;
                isResizingRight = false;
            }
            
            // Check if mouse is over clip body (not resize handles)
            if (mouseTime >= clipStart && mouseTime <= clipEnd && !isResizingLeft && !isResizingRight) {
                // Select clip
                if (io.MouseClicked[0]) {
                    selectedClips_.clear();
                    selectedClips_.push_back({i, 0});
                    isDraggingClip = true;
                    draggedTrackIndex = i;
                    dragStartOffset = mouseTime - clipStart;
                }
                
                // Drag clip
                if (isDraggingClip && draggedTrackIndex == i && io.MouseDown[0]) {
                    double newStartTime = mouseTime - dragStartOffset;
                    if (newStartTime >= 0.0) {
                        MoveClip(i, 0, newStartTime);
                    }
                } else if (!io.MouseDown[0]) {
                    isDraggingClip = false;
                }
                
                // Right click context menu
                if (io.MouseClicked[1]) {
                    selectedClips_.clear();
                    selectedClips_.push_back({i, 0});
                    ImGui::OpenPopup(("ClipContext" + std::to_string(i)).c_str());
                }
            }
            
            // Context menu
            if (ImGui::BeginPopup(("ClipContext" + std::to_string(i)).c_str())) {
                if (ImGui::MenuItem("Delete Clip")) {
                    DeleteClip(i, 0);
                }
                if (ImGui::MenuItem("Split Clip")) {
                    double splitTime = ScreenXToTime(mousePos.x, canvasPos, canvasSize);
                    SplitClip(i, 0, splitTime);
                }
                if (ImGui::MenuItem("Duplicate Clip")) {
                    // Would duplicate clip
                }
                ImGui::EndPopup();
            }
        }
    }
    
    // Double click to add clip
    if (io.MouseDoubleClicked[0]) {
        ImVec2 canvasPos = ImGui::GetCursorScreenPos();
        ImVec2 canvasSize = ImGui::GetContentRegionAvail();
        float normalizedX = (mousePos.x - canvasPos.x) / canvasSize.x;
        double clickTime = timeOffset_ + normalizedX * timeRange_;
        
        // Find track under mouse
        for (size_t i = 0; i < tracks.size(); ++i) {
            ImVec2 trackPos = ImGui::GetCursorScreenPos();
            float trackY = trackPos.y + i * 65.0f;
            if (mousePos.y >= trackY && mousePos.y <= trackY + 60.0f) {
                CreateClip(i, clickTime);
                break;
            }
        }
    }
}

void TimelineWindow::CreateClip(size_t trackIndex, double startTime) {
    if (!currentTimeline_) return;
    
    const auto& tracks = currentTimeline_->GetTracks();
    if (trackIndex >= tracks.size()) return;
    
    auto track = tracks[trackIndex];
    Asset::AnimationTrack* animTrack = dynamic_cast<Asset::AnimationTrack*>(track.get());
    
    if (animTrack) {
        // Set clip properties
        animTrack->startTime = startTime;
        animTrack->duration = 1.0; // Default duration
        
        // Would open asset picker to select animation clip
        // For now, just mark as created
    }
}

void TimelineWindow::DeleteClip(size_t trackIndex, size_t clipIndex) {
    if (!currentTimeline_) return;
    
    const auto& tracks = currentTimeline_->GetTracks();
    if (trackIndex >= tracks.size()) return;
    
    auto track = tracks[trackIndex];
    Asset::AnimationTrack* animTrack = dynamic_cast<Asset::AnimationTrack*>(track.get());
    
    if (animTrack) {
        // Clear animation clip
        animTrack->animationClip = nullptr;
        animTrack->startTime = 0.0;
        animTrack->duration = 0.0;
        
        // Remove from selection
        selectedClips_.erase(
            std::remove_if(selectedClips_.begin(), selectedClips_.end(),
                [trackIndex](const std::pair<size_t, size_t>& sel) {
                    return sel.first == trackIndex;
                }),
            selectedClips_.end()
        );
    }
}

void TimelineWindow::MoveClip(size_t trackIndex, size_t clipIndex, double newStartTime) {
    if (!currentTimeline_) return;
    
    const auto& tracks = currentTimeline_->GetTracks();
    if (trackIndex >= tracks.size()) return;
    
    auto track = tracks[trackIndex];
    track->startTime = std::max(0.0, newStartTime);
    
    // Update timeline duration if needed
    double trackEnd = track->startTime + track->duration;
    if (trackEnd > currentTimeline_->GetDuration()) {
        currentTimeline_->SetDuration(trackEnd);
    }
}

void TimelineWindow::ResizeClip(size_t trackIndex, size_t clipIndex, double newDuration) {
    if (!currentTimeline_) return;
    
    const auto& tracks = currentTimeline_->GetTracks();
    if (trackIndex >= tracks.size()) return;
    
    auto track = tracks[trackIndex];
    track->duration = std::max(0.1, newDuration);
    
    // Update timeline duration if needed
    double trackEnd = track->startTime + track->duration;
    if (trackEnd > currentTimeline_->GetDuration()) {
        currentTimeline_->SetDuration(trackEnd);
    }
}

void TimelineWindow::SplitClip(size_t trackIndex, size_t clipIndex, double splitTime) {
    if (!currentTimeline_) return;
    
    const auto& tracks = currentTimeline_->GetTracks();
    if (trackIndex >= tracks.size()) return;
    
    auto track = tracks[trackIndex];
    Asset::AnimationTrack* animTrack = dynamic_cast<Asset::AnimationTrack*>(track.get());
    
    if (animTrack && track->duration > 0.0) {
        double clipStart = track->startTime;
        double clipEnd = track->startTime + track->duration;
        
        // Ensure split time is within clip bounds
        if (splitTime <= clipStart || splitTime >= clipEnd) {
            return;
        }
        
        // Create a new track for the second part of the split clip
        auto newTrack = std::make_shared<Asset::AnimationTrack>();
        newTrack->startTime = splitTime;
        newTrack->duration = clipEnd - splitTime;
        newTrack->animationClip = animTrack->animationClip; // Share the same clip
        newTrack->muted = animTrack->muted;
        newTrack->locked = animTrack->locked;
        
        // Resize original clip
        track->duration = splitTime - clipStart;
        
        // Add new track to timeline
        currentTimeline_->AddTrack(newTrack);
        
        // Update timeline duration if needed
        double newTrackEnd = newTrack->startTime + newTrack->duration;
        if (newTrackEnd > currentTimeline_->GetDuration()) {
            currentTimeline_->SetDuration(newTrackEnd);
        }
        
        // Select the new clip
        selectedClips_.clear();
        selectedClips_.push_back({tracks.size(), 0}); // New track is at the end
    }
}

} // namespace UI
} // namespace Engine
