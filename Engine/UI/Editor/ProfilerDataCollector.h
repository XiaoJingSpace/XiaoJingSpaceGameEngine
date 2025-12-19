#pragma once

#include <deque>
#include <vector>
#include <map>
#include <string>
#include <chrono>
#include <mutex>

namespace Engine {
namespace UI {

/**
 * @brief Profiler Data Collector
 * 
 * Collects performance data from various engine systems
 * Thread-safe data collection for profiler window
 */
class ProfilerDataCollector {
public:
    ProfilerDataCollector();
    ~ProfilerDataCollector();
    
    /**
     * @brief Start collecting data
     */
    void Start();
    
    /**
     * @brief Stop collecting data
     */
    void Stop();
    
    /**
     * @brief Clear all collected data
     */
    void Clear();
    
    /**
     * @brief Update (call each frame)
     */
    void Update();
    
    // Data accessors
    const std::deque<float>& GetFPSData() const { return fpsData_; }
    const std::deque<float>& GetCPUTimeData() const { return cpuTimeData_; }
    const std::deque<float>& GetGPUTimeData() const { return gpuTimeData_; }
    const std::deque<float>& GetMemoryData() const { return memoryData_; }
    const std::deque<float>& GetDrawCallsData() const { return drawCallsData_; }
    const std::deque<float>& GetPhysicsTimeData() const { return physicsTimeData_; }
    
    // Function statistics
    struct FunctionStat {
        std::string name;
        int callCount = 0;
        float totalTime = 0.0f;
        float averageTime = 0.0f;
        float minTime = 0.0f;
        float maxTime = 0.0f;
    };
    
    const std::map<std::string, FunctionStat>& GetFunctionStats() const { return functionStats_; }
    
    // Record functions
    void RecordFPS(float fps);
    void RecordCPUTime(float cpuTime);
    void RecordGPUTime(float gpuTime);
    void RecordMemory(float memoryMB);
    void RecordDrawCalls(int drawCalls);
    void RecordPhysicsTime(float physicsTime);
    void RecordFunctionCall(const std::string& functionName, float duration);

private:
    bool isCollecting_ = false;
    int maxSamples_ = 1000;
    
    // Performance data (circular buffers)
    std::deque<float> fpsData_;
    std::deque<float> cpuTimeData_;
    std::deque<float> gpuTimeData_;
    std::deque<float> memoryData_;
    std::deque<float> drawCallsData_;
    std::deque<float> physicsTimeData_;
    
    // Function statistics
    std::map<std::string, FunctionStat> functionStats_;
    
    // Thread safety
    mutable std::mutex dataMutex_;
    
    // Helper methods
    void AddSample(std::deque<float>& data, float value);
    void UpdateFunctionStat(const std::string& functionName, float duration);
};

} // namespace UI
} // namespace Engine
