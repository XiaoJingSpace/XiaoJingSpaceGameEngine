#pragma once

namespace Engine {

/**
 * @brief Fixed update manager for physics timestep
 * 
 * Manages fixed timestep updates for physics and MonoBehaviour FixedUpdate.
 * Uses accumulator pattern to ensure consistent physics timestep.
 */
class FixedUpdateManager {
public:
    /// <summary>
    /// Initialize fixed update manager
    /// </summary>
    static void Initialize(float fixedDeltaTime = 0.02f);
    
    /// <summary>
    /// Update fixed timestep logic
    /// Returns true if FixedUpdate should be called
    /// </summary>
    static bool Update(float deltaTime);
    
    /// <summary>
    /// Get fixed delta time
    /// </summary>
    static float GetFixedDeltaTime() { return s_fixedDeltaTime; }
    
    /// <summary>
    /// Set fixed delta time
    /// </summary>
    static void SetFixedDeltaTime(float fixedDeltaTime);
    
    /// <summary>
    /// Get maximum allowed timestep (to prevent spiral of death)
    /// </summary>
    static float GetMaxTimestep() { return s_maxTimestep; }
    
    /// <summary>
    /// Set maximum allowed timestep
    /// </summary>
    static void SetMaxTimestep(float maxTimestep);

private:
    static float s_fixedDeltaTime;
    static float s_accumulator;
    static float s_maxTimestep;
};

} // namespace Engine
