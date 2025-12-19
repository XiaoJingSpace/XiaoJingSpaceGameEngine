#include "TimeManager.h"
#include "ScriptingBridge.h"

namespace Engine {

float TimeManager::s_timeScale = 1.0f;
float TimeManager::s_fixedDeltaTime = 0.02f; // Default 50Hz
float TimeManager::s_time = 0.0f;
float TimeManager::s_unscaledTime = 0.0f;
float TimeManager::s_realtimeSinceStartup = 0.0f;
int TimeManager::s_frameCount = 0;

void TimeManager::Update(float deltaTime, float realtimeSinceStartup) {
    s_unscaledTime += deltaTime;
    s_time += deltaTime * s_timeScale;
    s_realtimeSinceStartup = realtimeSinceStartup;
    s_frameCount++;
    
    // Update C# Time class
    ScriptingBridge::UpdateTime(deltaTime, realtimeSinceStartup);
}

void TimeManager::Reset() {
    s_time = 0.0f;
    s_unscaledTime = 0.0f;
    s_realtimeSinceStartup = 0.0f;
    s_frameCount = 0;
}

void TimeManager::SetTimeScale(float scale) {
    s_timeScale = (scale < 0.0f) ? 0.0f : scale;
}

void TimeManager::SetFixedDeltaTime(float fixedDeltaTime) {
    s_fixedDeltaTime = (fixedDeltaTime < 0.0f) ? 0.0f : fixedDeltaTime;
}

} // namespace Engine
