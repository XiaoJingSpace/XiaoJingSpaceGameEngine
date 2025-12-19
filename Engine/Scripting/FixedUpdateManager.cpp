#include "FixedUpdateManager.h"
#include "TimeManager.h"

namespace Engine {

float FixedUpdateManager::s_fixedDeltaTime = 0.02f; // Default 50Hz
float FixedUpdateManager::s_accumulator = 0.0f;
float FixedUpdateManager::s_maxTimestep = 0.25f; // Max 250ms per frame

void FixedUpdateManager::Initialize(float fixedDeltaTime) {
    s_fixedDeltaTime = fixedDeltaTime;
    s_accumulator = 0.0f;
    TimeManager::SetFixedDeltaTime(fixedDeltaTime);
}

bool FixedUpdateManager::Update(float deltaTime) {
    // Clamp deltaTime to prevent spiral of death
    if (deltaTime > s_maxTimestep) {
        deltaTime = s_maxTimestep;
    }
    
    // Add to accumulator
    s_accumulator += deltaTime;
    
    // Check if we should do a fixed update
    if (s_accumulator >= s_fixedDeltaTime) {
        s_accumulator -= s_fixedDeltaTime;
        return true;
    }
    
    return false;
}

void FixedUpdateManager::SetFixedDeltaTime(float fixedDeltaTime) {
    s_fixedDeltaTime = (fixedDeltaTime < 0.0f) ? 0.0f : fixedDeltaTime;
    TimeManager::SetFixedDeltaTime(fixedDeltaTime);
}

void FixedUpdateManager::SetMaxTimestep(float maxTimestep) {
    s_maxTimestep = (maxTimestep < 0.0f) ? 0.0f : maxTimestep;
}

} // namespace Engine
