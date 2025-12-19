#pragma once

#include <cstdint>

namespace Engine {

/**
 * @brief Scripting bridge for C# integration
 * 
 * Provides C-style exported functions for P/Invoke from C#.
 * This bridge layer allows C# scripts to call C++ engine functions
 * and C++ engine to call C# lifecycle methods.
 */
class ScriptingBridge {
public:
    // Lifecycle scheduler methods (called from C#)
    // These are static methods that will be exported as C functions for P/Invoke
    
    /// <summary>
    /// Initialize all registered MonoBehaviour components (Awake + OnEnable)
    /// Called when scene is loaded or objects are created
    /// </summary>
    static void InitializeComponents();
    
    /// <summary>
    /// Start all registered MonoBehaviour components
    /// Called before the first frame update
    /// </summary>
    static void StartComponents();
    
    /// <summary>
    /// FixedUpdate all registered MonoBehaviour components
    /// Called at fixed timestep intervals (physics)
    /// </summary>
    static void FixedUpdateComponents();
    
    /// <summary>
    /// Update all registered MonoBehaviour components
    /// Called every frame
    /// </summary>
    static void UpdateComponents();
    
    /// <summary>
    /// LateUpdate all registered MonoBehaviour components
    /// Called after all Updates
    /// </summary>
    static void LateUpdateComponents();
    
    /// <summary>
    /// OnGUI for all registered MonoBehaviour components
    /// Called for GUI rendering
    /// </summary>
    static void OnGUIComponents();
    
    /// <summary>
    /// Destroy all components marked for destruction
    /// Called at the end of each frame
    /// </summary>
    static void DestroyComponents();
    
    // Time management (called from C++ engine)
    
    /// <summary>
    /// Update Time class values
    /// Called every frame from engine main loop
    /// </summary>
    static void UpdateTime(float deltaTime, float realtimeSinceStartup);
    
    // Component destruction check (called from C#)
    
    /// <summary>
    /// Check if a MonoBehaviour component should be destroyed
    /// Called from C# LifecycleScheduler to check native-side destruction flag
    /// </summary>
    static bool IsMonoBehaviourDestroyed(void* componentPtr);
};

} // namespace Engine

// C-style exported functions for P/Invoke
extern "C" {

/// <summary>
/// Check if a MonoBehaviour component is destroyed (native side)
/// Entry point: MonoBehaviour_IsDestroyed
/// </summary>
bool MonoBehaviour_IsDestroyed(void* componentPtr);

/// <summary>
/// Update Time class values
/// Entry point: Time_Update
/// </summary>
void Time_Update(float deltaTime, float realtimeSinceStartup);

} // extern "C"
