#pragma once

#include "../EditorWindow.h"
#include "../ProfilerDataCollector.h"
#include <memory>
#include <string>
#include <vector>
#include <deque>

namespace Engine {
namespace UI {

/**
 * @brief Profiler Window
 * 
 * Unity-style profiler window for performance analysis
 * Supports CPU, GPU, memory, rendering, audio, and physics profiling
 */
class ProfilerWindow : public EditorWindow {
public:
    ProfilerWindow();
    ~ProfilerWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Profiler state
    bool isRecording_ = false;
    bool isPaused_ = false;
    float recordDuration_ = 10.0f; // Seconds of data to keep
    int maxSamples_ = 1000; // Maximum number of samples
    
    // Data collector
    ProfilerDataCollector dataCollector_;
    
    // Profiler tabs
    enum class ProfilerTab {
        CPU,
        GPU,
        Memory,
        Rendering,
        Audio,
        Physics
    };
    ProfilerTab currentTab_ = ProfilerTab::CPU;
    
    // UI rendering
    void RenderToolbar();
    void RenderCPUProfiler();
    void RenderGPUProfiler();
    void RenderMemoryProfiler();
    void RenderRenderingProfiler();
    void RenderAudioProfiler();
    void RenderPhysicsProfiler();
    
    // Chart rendering
    void DrawPerformanceChart(const std::string& label, const std::deque<float>& data, 
                              float minValue, float maxValue, const ImVec2& size);
    void DrawHistogram(const std::string& label, const std::vector<float>& data,
                      float minValue, float maxValue, const ImVec2& size);
};

} // namespace UI
} // namespace Engine
