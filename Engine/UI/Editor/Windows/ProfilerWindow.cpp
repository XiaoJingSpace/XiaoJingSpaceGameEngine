#include "ProfilerWindow.h"
#include "../ProfilerDataCollector.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

ProfilerWindow::ProfilerWindow() {
    SetTitle("Profiler");
    SetSize(1000, 600);
}

void ProfilerWindow::OnEnable() {
    isRecording_ = false;
    isPaused_ = false;
    currentTab_ = ProfilerTab::CPU;
    dataCollector_.Start();
}

void ProfilerWindow::OnDisable() {
    dataCollector_.Stop();
}

void ProfilerWindow::OnGUI() {
    // Update data collector if recording
    if (isRecording_ && !isPaused_) {
        dataCollector_.Update();
    }
    
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Tab bar
    if (ImGui::BeginTabBar("ProfilerTabs")) {
        if (ImGui::BeginTabItem("CPU")) {
            currentTab_ = ProfilerTab::CPU;
            RenderCPUProfiler();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("GPU")) {
            currentTab_ = ProfilerTab::GPU;
            RenderGPUProfiler();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Memory")) {
            currentTab_ = ProfilerTab::Memory;
            RenderMemoryProfiler();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Rendering")) {
            currentTab_ = ProfilerTab::Rendering;
            RenderRenderingProfiler();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Audio")) {
            currentTab_ = ProfilerTab::Audio;
            RenderAudioProfiler();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Physics")) {
            currentTab_ = ProfilerTab::Physics;
            RenderPhysicsProfiler();
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
}

void ProfilerWindow::RenderToolbar() {
    // Record/Pause/Stop buttons
    if (ImGui::Button(isRecording_ ? (isPaused_ ? "Resume" : "Pause") : "Record")) {
        if (!isRecording_) {
            isRecording_ = true;
            isPaused_ = false;
            dataCollector_.Start();
        } else {
            isPaused_ = !isPaused_;
        }
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Stop")) {
        isRecording_ = false;
        isPaused_ = false;
        dataCollector_.Stop();
    }
    ImGui::SameLine();
    
    ImGui::Separator();
    ImGui::SameLine();
    
    // Clear button
    if (ImGui::Button("Clear")) {
        dataCollector_.Clear();
    }
    ImGui::SameLine();
    
    // Record duration
    ImGui::Text("Duration:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::DragFloat("##Duration", &recordDuration_, 0.1f, 1.0f, 60.0f);
}

void ProfilerWindow::RenderCPUProfiler() {
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // FPS chart
    ImGui::Text("FPS");
    const auto& fpsData = dataCollector_.GetFPSData();
    float maxFPS = 120.0f;
    if (!fpsData.empty()) {
        maxFPS = *std::max_element(fpsData.begin(), fpsData.end()) * 1.2f;
        maxFPS = std::max(maxFPS, 60.0f);
    }
    DrawPerformanceChart("FPS", fpsData, 0.0f, maxFPS, ImVec2(contentSize.x, 150));
    
    // Display current FPS
    if (!fpsData.empty()) {
        ImGui::Text("Current FPS: %.2f", fpsData.back());
        ImGui::SameLine();
        float avgFPS = 0.0f;
        for (float fps : fpsData) {
            avgFPS += fps;
        }
        if (!fpsData.empty()) {
            avgFPS /= fpsData.size();
        }
        ImGui::Text("Average FPS: %.2f", avgFPS);
    }
    
    ImGui::Spacing();
    
    // CPU time chart
    ImGui::Text("CPU Time (ms)");
    const auto& cpuTimeData = dataCollector_.GetCPUTimeData();
    float maxCPUTime = 100.0f;
    if (!cpuTimeData.empty()) {
        maxCPUTime = *std::max_element(cpuTimeData.begin(), cpuTimeData.end()) * 1.2f;
        maxCPUTime = std::max(maxCPUTime, 16.67f);
    }
    DrawPerformanceChart("CPU Time", cpuTimeData, 0.0f, maxCPUTime, ImVec2(contentSize.x, 150));
    
    // Display current CPU time
    if (!cpuTimeData.empty()) {
        ImGui::Text("Current CPU Time: %.2f ms", cpuTimeData.back());
    }
    
    ImGui::Spacing();
    
    // Function call statistics
    ImGui::Text("Function Calls");
    const auto& functionStats = dataCollector_.GetFunctionStats();
    
    // Display function statistics table
    if (ImGui::BeginTable("FunctionStats", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_Sortable)) {
        ImGui::TableSetupColumn("Function", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Calls", ImGuiTableColumnFlags_WidthFixed, 80);
        ImGui::TableSetupColumn("Total Time (ms)", ImGuiTableColumnFlags_WidthFixed, 120);
        ImGui::TableSetupColumn("Avg Time (ms)", ImGuiTableColumnFlags_WidthFixed, 120);
        ImGui::TableHeadersRow();
        
        // Display function statistics
        std::vector<std::pair<std::string, ProfilerDataCollector::FunctionStat>> sortedStats;
        for (const auto& [name, stat] : functionStats) {
            sortedStats.push_back({name, stat});
        }
        
        // Sort by total time (descending)
        std::sort(sortedStats.begin(), sortedStats.end(),
            [](const auto& a, const auto& b) {
                return a.second.totalTime > b.second.totalTime;
            });
        
        // Display top 20 functions
        int displayCount = std::min(20, static_cast<int>(sortedStats.size()));
        for (int i = 0; i < displayCount; ++i) {
            const auto& [name, stat] = sortedStats[i];
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%s", name.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%d", stat.callCount);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", stat.totalTime);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", stat.averageTime);
        }
        
        ImGui::EndTable();
    }
}

void ProfilerWindow::RenderGPUProfiler() {
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // GPU time chart
    ImGui::Text("GPU Time (ms)");
    const auto& gpuTimeData = dataCollector_.GetGPUTimeData();
    float maxGPUTime = 100.0f;
    if (!gpuTimeData.empty()) {
        maxGPUTime = *std::max_element(gpuTimeData.begin(), gpuTimeData.end()) * 1.2f;
        maxGPUTime = std::max(maxGPUTime, 16.67f);
    }
    DrawPerformanceChart("GPU Time", gpuTimeData, 0.0f, maxGPUTime, ImVec2(contentSize.x, 150));
    
    // Display current GPU time
    if (!gpuTimeData.empty()) {
        ImGui::Text("Current GPU Time: %.2f ms", gpuTimeData.back());
        ImGui::SameLine();
        float avgGPUTime = 0.0f;
        for (float time : gpuTimeData) {
            avgGPUTime += time;
        }
        if (!gpuTimeData.empty()) {
            avgGPUTime /= gpuTimeData.size();
        }
        ImGui::Text("Average GPU Time: %.2f ms", avgGPUTime);
    }
    
    ImGui::Spacing();
    
    // GPU statistics
    ImGui::Text("GPU Statistics");
    if (ImGui::BeginTable("GPUStats", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Metric");
        ImGui::TableSetupColumn("Value");
        ImGui::TableHeadersRow();
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("GPU Memory Usage");
        ImGui::TableNextColumn();
        ImGui::Text("(Not available)");
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("GPU Utilization");
        ImGui::TableNextColumn();
        ImGui::Text("(Not available)");
        
        ImGui::EndTable();
    }
}

void ProfilerWindow::RenderMemoryProfiler() {
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Memory usage chart
    ImGui::Text("Memory Usage (MB)");
    const auto& memoryData = dataCollector_.GetMemoryData();
    float maxMemory = 1000.0f;
    if (!memoryData.empty()) {
        maxMemory = *std::max_element(memoryData.begin(), memoryData.end()) * 1.2f;
        maxMemory = std::max(maxMemory, 100.0f);
    }
    DrawPerformanceChart("Memory", memoryData, 0.0f, maxMemory, ImVec2(contentSize.x, 150));
    
    // Display current memory
    if (!memoryData.empty()) {
        ImGui::Text("Current Memory: %.2f MB", memoryData.back());
        ImGui::SameLine();
        float minMemory = *std::min_element(memoryData.begin(), memoryData.end());
        float maxMemoryVal = *std::max_element(memoryData.begin(), memoryData.end());
        ImGui::Text("Range: %.2f - %.2f MB", minMemory, maxMemoryVal);
    }
    
    ImGui::Spacing();
    
    // Memory statistics
    ImGui::Text("Memory Statistics");
    if (ImGui::BeginTable("MemoryStats", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Category");
        ImGui::TableSetupColumn("Usage (MB)");
        ImGui::TableHeadersRow();
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Total Allocated");
        ImGui::TableNextColumn();
        if (!memoryData.empty()) {
            ImGui::Text("%.2f", memoryData.back());
        } else {
            ImGui::Text("N/A");
        }
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Peak Memory");
        ImGui::TableNextColumn();
        if (!memoryData.empty()) {
            float peak = *std::max_element(memoryData.begin(), memoryData.end());
            ImGui::Text("%.2f", peak);
        } else {
            ImGui::Text("N/A");
        }
        
        ImGui::EndTable();
    }
}

void ProfilerWindow::RenderRenderingProfiler() {
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Draw calls chart
    ImGui::Text("Draw Calls");
    const auto& drawCallsData = dataCollector_.GetDrawCallsData();
    float maxDrawCalls = 1000.0f;
    if (!drawCallsData.empty()) {
        maxDrawCalls = *std::max_element(drawCallsData.begin(), drawCallsData.end()) * 1.2f;
        maxDrawCalls = std::max(maxDrawCalls, 100.0f);
    }
    DrawPerformanceChart("Draw Calls", drawCallsData, 0.0f, maxDrawCalls, ImVec2(contentSize.x, 150));
    
    // Display current draw calls
    if (!drawCallsData.empty()) {
        ImGui::Text("Current Draw Calls: %.0f", drawCallsData.back());
        ImGui::SameLine();
        float avgDrawCalls = 0.0f;
        for (float calls : drawCallsData) {
            avgDrawCalls += calls;
        }
        if (!drawCallsData.empty()) {
            avgDrawCalls /= drawCallsData.size();
        }
        ImGui::Text("Average Draw Calls: %.0f", avgDrawCalls);
    }
    
    ImGui::Spacing();
    
    // Rendering statistics
    ImGui::Text("Rendering Statistics");
    if (ImGui::BeginTable("RenderingStats", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Metric");
        ImGui::TableSetupColumn("Value");
        ImGui::TableHeadersRow();
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Batches");
        ImGui::TableNextColumn();
        ImGui::Text("(Not available)");
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("SetPass Calls");
        ImGui::TableNextColumn();
        ImGui::Text("(Not available)");
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Triangles");
        ImGui::TableNextColumn();
        ImGui::Text("(Not available)");
        
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Vertices");
        ImGui::TableNextColumn();
        ImGui::Text("(Not available)");
        
        ImGui::EndTable();
    }
}

void ProfilerWindow::RenderAudioProfiler() {
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Audio statistics
    ImGui::Text("Audio Statistics");
    // Display audio source and clip statistics
    // Placeholder
}

void ProfilerWindow::RenderPhysicsProfiler() {
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Physics update time chart
    ImGui::Text("Physics Update Time (ms)");
    const auto& physicsTimeData = dataCollector_.GetPhysicsTimeData();
    DrawPerformanceChart("Physics Time", physicsTimeData, 0.0f, 50.0f, ImVec2(contentSize.x, 150));
    
    ImGui::Spacing();
    
    // Physics statistics
    ImGui::Text("Physics Statistics");
    // Display physics update and collision detection statistics
    // Placeholder
}

void ProfilerWindow::DrawPerformanceChart(const std::string& label, const std::deque<float>& data,
                                         float minValue, float maxValue, const ImVec2& size) {
    if (data.empty()) {
        ImGui::Text("No data");
        return;
    }
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw grid
    int numLines = 5;
    ImU32 gridColor = IM_COL32(60, 60, 60, 255);
    for (int i = 0; i <= numLines; ++i) {
        float y = canvasPos.y + (canvasSize.y / numLines) * i;
        drawList->AddLine(ImVec2(canvasPos.x, y), ImVec2(canvasPos.x + canvasSize.x, y), gridColor);
    }
    
    // Draw chart line
    if (data.size() > 1) {
        std::vector<ImVec2> points;
        points.reserve(data.size());
        
        float valueRange = maxValue - minValue;
        if (valueRange <= 0.0f) valueRange = 1.0f;
        
        for (size_t i = 0; i < data.size(); ++i) {
            float x = canvasPos.x + (canvasSize.x / static_cast<float>(data.size() - 1)) * static_cast<float>(i);
            float normalizedValue = (data[i] - minValue) / valueRange;
            float y = canvasPos.y + canvasSize.y - (normalizedValue * canvasSize.y);
            points.push_back(ImVec2(x, y));
        }
        
        ImU32 lineColor = IM_COL32(0, 255, 0, 255);
        for (size_t i = 0; i < points.size() - 1; ++i) {
            drawList->AddLine(points[i], points[i + 1], lineColor, 2.0f);
        }
    }
    
    // Update cursor
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x,
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y));
}

void ProfilerWindow::DrawHistogram(const std::string& label, const std::vector<float>& data,
                                  float minValue, float maxValue, const ImVec2& size) {
    if (data.empty()) {
        ImGui::Text("No data");
        return;
    }
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw histogram bars
    float barWidth = canvasSize.x / static_cast<float>(data.size());
    float valueRange = maxValue - minValue;
    if (valueRange <= 0.0f) valueRange = 1.0f;
    
    for (size_t i = 0; i < data.size(); ++i) {
        float normalizedValue = (data[i] - minValue) / valueRange;
        float barHeight = normalizedValue * canvasSize.y;
        
        ImVec2 barPos(canvasPos.x + barWidth * static_cast<float>(i), canvasPos.y + canvasSize.y - barHeight);
        ImVec2 barSize(barWidth - 1, barHeight);
        
        ImU32 barColor = IM_COL32(100, 150, 255, 255);
        drawList->AddRectFilled(barPos, ImVec2(barPos.x + barSize.x, barPos.y + barSize.y), barColor);
    }
    
    // Update cursor
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x,
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y));
}

} // namespace UI
} // namespace Engine
