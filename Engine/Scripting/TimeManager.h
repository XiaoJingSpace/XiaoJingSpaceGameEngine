#pragma once

namespace Engine {

/**
 * @brief Time manager for C# Time class integration
 * 
 * Manages time values that are exposed to C# scripts through Time class.
 * This class tracks deltaTime, time, realtimeSinceStartup, etc.
 */
class TimeManager {
public:
    /// <summary>
    /// Update time values (called every frame from engine main loop)
    /// </summary>
    static void Update(float deltaTime, float realtimeSinceStartup);
    
    /// <summary>
    /// Reset time values (called when game restarts)
    /// </summary>
    static void Reset();
    
    /// <summary>
    /// Get current time scale
    /// </summary>
    static float GetTimeScale() { return s_timeScale; }
    
    /// <summary>
    /// Set time scale (for slow motion effects)
    /// </summary>
    static void SetTimeScale(float scale);
    
    /// <summary>
    /// Get fixed delta time (for physics)
    /// </summary>
    static float GetFixedDeltaTime() { return s_fixedDeltaTime; }
    
    /// <summary>
    /// Set fixed delta time
    /// </summary>
    static void SetFixedDeltaTime(float fixedDeltaTime);

private:
    static float s_timeScale;
    static float s_fixedDeltaTime;
    static float s_time;
    static float s_unscaledTime;
    static float s_realtimeSinceStartup;
    static int s_frameCount;
};

} // namespace Engine
