#include "ProfilerDataCollector.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

ProfilerDataCollector::ProfilerDataCollector() {
    maxSamples_ = 1000;
    isCollecting_ = false;
}

ProfilerDataCollector::~ProfilerDataCollector() {
    Stop();
}

void ProfilerDataCollector::Start() {
    std::lock_guard<std::mutex> lock(dataMutex_);
    isCollecting_ = true;
}

void ProfilerDataCollector::Stop() {
    std::lock_guard<std::mutex> lock(dataMutex_);
    isCollecting_ = false;
}

void ProfilerDataCollector::Clear() {
    std::lock_guard<std::mutex> lock(dataMutex_);
    
    fpsData_.clear();
    cpuTimeData_.clear();
    gpuTimeData_.clear();
    memoryData_.clear();
    drawCallsData_.clear();
    physicsTimeData_.clear();
    functionStats_.clear();
}

void ProfilerDataCollector::Update() {
    if (!isCollecting_) return;
    
    // Update is called each frame
    // In a full implementation, would collect data from engine systems
}

void ProfilerDataCollector::RecordFPS(float fps) {
    if (!isCollecting_) return;
    
    std::lock_guard<std::mutex> lock(dataMutex_);
    AddSample(fpsData_, fps);
}

void ProfilerDataCollector::RecordCPUTime(float cpuTime) {
    if (!isCollecting_) return;
    
    std::lock_guard<std::mutex> lock(dataMutex_);
    AddSample(cpuTimeData_, cpuTime);
}

void ProfilerDataCollector::RecordGPUTime(float gpuTime) {
    if (!isCollecting_) return;
    
    std::lock_guard<std::mutex> lock(dataMutex_);
    AddSample(gpuTimeData_, gpuTime);
}

void ProfilerDataCollector::RecordMemory(float memoryMB) {
    if (!isCollecting_) return;
    
    std::lock_guard<std::mutex> lock(dataMutex_);
    AddSample(memoryData_, memoryMB);
}

void ProfilerDataCollector::RecordDrawCalls(int drawCalls) {
    if (!isCollecting_) return;
    
    std::lock_guard<std::mutex> lock(dataMutex_);
    AddSample(drawCallsData_, static_cast<float>(drawCalls));
}

void ProfilerDataCollector::RecordPhysicsTime(float physicsTime) {
    if (!isCollecting_) return;
    
    std::lock_guard<std::mutex> lock(dataMutex_);
    AddSample(physicsTimeData_, physicsTime);
}

void ProfilerDataCollector::RecordFunctionCall(const std::string& functionName, float duration) {
    if (!isCollecting_) return;
    
    std::lock_guard<std::mutex> lock(dataMutex_);
    UpdateFunctionStat(functionName, duration);
}

void ProfilerDataCollector::AddSample(std::deque<float>& data, float value) {
    data.push_back(value);
    if (data.size() > static_cast<size_t>(maxSamples_)) {
        data.pop_front();
    }
}

void ProfilerDataCollector::UpdateFunctionStat(const std::string& functionName, float duration) {
    auto& stat = functionStats_[functionName];
    stat.name = functionName;
    stat.callCount++;
    stat.totalTime += duration;
    stat.averageTime = stat.totalTime / static_cast<float>(stat.callCount);
    
    if (stat.callCount == 1) {
        stat.minTime = duration;
        stat.maxTime = duration;
    } else {
        stat.minTime = std::min(stat.minTime, duration);
        stat.maxTime = std::max(stat.maxTime, duration);
    }
}

} // namespace UI
} // namespace Engine
