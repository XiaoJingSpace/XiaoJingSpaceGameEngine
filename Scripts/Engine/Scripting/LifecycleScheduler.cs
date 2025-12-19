using System;
using System.Collections.Generic;
using System.Linq;

namespace Engine
{
    /// <summary>
    /// Manages MonoBehaviour lifecycle method calls.
    /// Ensures Unity-compatible execution order:
    /// 1. Awake (once, when object is created)
    /// 2. OnEnable (when enabled, and after Awake)
    /// 3. Start (once, before first Update, only if enabled)
    /// 4. FixedUpdate (fixed timestep, physics)
    /// 5. Update (every frame)
    /// 6. LateUpdate (after all Updates)
    /// 7. OnGUI (GUI rendering)
    /// 8. OnDisable (when disabled)
    /// 9. OnDestroy (when destroyed)
    /// 
    /// Unity Execution Order Notes:
    /// - Awake is called before Start, regardless of enabled state
    /// - OnEnable is called after Awake if enabled, and every time enabled becomes true
    /// - Start is called only once, before first Update, and only if enabled
    /// - FixedUpdate runs at fixed intervals, independent of frame rate
    /// - Update runs every frame
    /// - LateUpdate runs after all Updates
    /// - OnGUI runs multiple times per frame for GUI events
    /// - OnDisable is called when disabled or GameObject becomes inactive
    /// - OnDestroy is called when the object is destroyed
    /// </summary>
    public static class LifecycleScheduler
    {
        // Component state tracking
        private class ComponentState
        {
            public MonoBehaviour component;
            public bool hasAwaken = false;
            public bool hasStarted = false;
            public bool wasEnabledLastFrame = false;
            public bool isMarkedForDestroy = false;
        }

        private static readonly List<ComponentState> s_AllComponents = new List<ComponentState>();
        private static readonly List<ComponentState> s_ComponentsToRemove = new List<ComponentState>();
        private static readonly List<ComponentState> s_ComponentsToAdd = new List<ComponentState>();

        private static bool s_IsUpdating = false;
        private static bool s_HasStartedFirstFrame = false;

        /// <summary>
        /// Register a MonoBehaviour for lifecycle management.
        /// </summary>
        public static void RegisterComponent(MonoBehaviour component)
        {
            if (component == null)
            {
                return;
            }

            var state = new ComponentState
            {
                component = component,
                hasAwaken = false,
                hasStarted = false,
                wasEnabledLastFrame = component.enabled
            };

            if (s_IsUpdating)
            {
                s_ComponentsToAdd.Add(state);
            }
            else
            {
                s_AllComponents.Add(state);
            }
        }

        /// <summary>
        /// Unregister a MonoBehaviour from lifecycle management.
        /// </summary>
        public static void UnregisterComponent(MonoBehaviour component)
        {
            if (component == null)
            {
                return;
            }

            if (s_IsUpdating)
            {
                var state = s_AllComponents.FirstOrDefault(s => s.component == component);
                if (state != null)
                {
                    s_ComponentsToRemove.Add(state);
                }
            }
            else
            {
                s_AllComponents.RemoveAll(s => s.component == component);
            }
        }

        /// <summary>
        /// Initialize all registered components (Awake + OnEnable).
        /// Called when objects are first created.
        /// </summary>
        public static void InitializeComponents()
        {
            s_IsUpdating = true;

            try
            {
                // Process Awake for all components that haven't awakened
                foreach (var state in s_AllComponents)
                {
                    if (!state.hasAwaken && state.component != null)
                    {
                        try
                        {
                            state.component.InternalAwake();
                            state.hasAwaken = true;
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in Awake for {state.component.GetType().Name}: {e}");
                        }
                    }
                }

                // Process OnEnable for enabled components
                foreach (var state in s_AllComponents)
                {
                    if (state.hasAwaken && state.component != null && state.component.enabled)
                    {
                        try
                        {
                            state.component.InternalOnEnable();
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in OnEnable for {state.component.GetType().Name}: {e}");
                        }
                    }
                }
            }
            finally
            {
                ProcessPendingChanges();
                s_IsUpdating = false;
            }
        }

        /// <summary>
        /// Update Start lifecycle for all components.
        /// Called before the first Update frame.
        /// This should be called once at the beginning of the game loop.
        /// </summary>
        public static void StartComponents()
        {
            if (s_HasStartedFirstFrame)
            {
                return; // Start has already been called
            }

            s_IsUpdating = true;

            try
            {
                foreach (var state in s_AllComponents)
                {
                    if (state.hasAwaken && !state.hasStarted && state.component != null)
                    {
                        if (state.component.enabled && state.component.isActiveAndEnabled)
                        {
                            try
                            {
                                state.component.InternalStart();
                                state.hasStarted = true;
                            }
                            catch (Exception e)
                            {
                                Debug.LogError($"Exception in Start for {state.component.GetType().Name}: {e}");
                            }
                        }
                    }
                }

                s_HasStartedFirstFrame = true;
            }
            finally
            {
                ProcessPendingChanges();
                s_IsUpdating = false;
            }
        }

        /// <summary>
        /// Update FixedUpdate lifecycle for all components.
        /// Called at fixed timestep intervals (physics).
        /// Also updates coroutines that are waiting for FixedUpdate.
        /// </summary>
        public static void FixedUpdateComponents()
        {
            s_IsUpdating = true;

            try
            {
                // Update coroutines waiting for FixedUpdate
                CoroutineManager.UpdateCoroutines(Time.fixedDeltaTime, isFixedUpdate: true, isEndOfFrame: false);

                foreach (var state in s_AllComponents)
                {
                    if (state.component == null || state.isMarkedForDestroy)
                    {
                        continue;
                    }

                    if (state.hasStarted && state.component.enabled && state.component.isActiveAndEnabled)
                    {
                        try
                        {
                            state.component.InternalFixedUpdate();
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in FixedUpdate for {state.component.GetType().Name}: {e}");
                        }
                    }
                }
            }
            finally
            {
                ProcessPendingChanges();
                s_IsUpdating = false;
            }
        }

        /// <summary>
        /// Update Update lifecycle for all components.
        /// Called every frame.
        /// Also updates coroutines.
        /// </summary>
        public static void UpdateComponents()
        {
            s_IsUpdating = true;

            try
            {
                // Update coroutines
                CoroutineManager.UpdateCoroutines(Time.deltaTime, isFixedUpdate: false, isEndOfFrame: false);

                // Handle OnEnable/OnDisable state changes
                foreach (var state in s_AllComponents)
                {
                    if (state.component == null || state.isMarkedForDestroy)
                    {
                        continue;
                    }

                    bool isEnabled = state.component.enabled && state.component.isActiveAndEnabled;

                    // OnEnable: component just became enabled
                    if (!state.wasEnabledLastFrame && isEnabled && state.hasAwaken)
                    {
                        try
                        {
                            state.component.InternalOnEnable();
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in OnEnable for {state.component.GetType().Name}: {e}");
                        }
                    }

                    // OnDisable: component just became disabled
                    if (state.wasEnabledLastFrame && !isEnabled && state.hasAwaken)
                    {
                        try
                        {
                            state.component.InternalOnDisable();
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in OnDisable for {state.component.GetType().Name}: {e}");
                        }
                    }

                    state.wasEnabledLastFrame = isEnabled;
                }

                // Call Update for enabled components
                foreach (var state in s_AllComponents)
                {
                    if (state.component == null || state.isMarkedForDestroy)
                    {
                        continue;
                    }

                    if (state.hasStarted && state.component.enabled && state.component.isActiveAndEnabled)
                    {
                        try
                        {
                            state.component.InternalUpdate();
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in Update for {state.component.GetType().Name}: {e}");
                        }
                    }
                }
            }
            finally
            {
                ProcessPendingChanges();
                s_IsUpdating = false;
            }
        }

        /// <summary>
        /// Update LateUpdate lifecycle for all components.
        /// Called after all Updates.
        /// </summary>
        public static void LateUpdateComponents()
        {
            s_IsUpdating = true;

            try
            {
                foreach (var state in s_AllComponents)
                {
                    if (state.component == null || state.isMarkedForDestroy)
                    {
                        continue;
                    }

                    if (state.hasStarted && state.component.enabled && state.component.isActiveAndEnabled)
                    {
                        try
                        {
                            state.component.InternalLateUpdate();
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in LateUpdate for {state.component.GetType().Name}: {e}");
                        }
                    }
                }
            }
            finally
            {
                ProcessPendingChanges();
                s_IsUpdating = false;
            }
        }

        /// <summary>
        /// Update OnGUI lifecycle for all components.
        /// Called for GUI rendering.
        /// OnGUI may be called multiple times per frame.
        /// </summary>
        public static void OnGUIComponents()
        {
            s_IsUpdating = true;

            try
            {
                // Update coroutines waiting for end of frame
                CoroutineManager.UpdateCoroutines(Time.deltaTime, isFixedUpdate: false, isEndOfFrame: true);

                foreach (var state in s_AllComponents)
                {
                    if (state.component == null || state.isMarkedForDestroy)
                    {
                        continue;
                    }

                    if (state.hasStarted && state.component.enabled && state.component.isActiveAndEnabled)
                    {
                        try
                        {
                            state.component.InternalOnGUI();
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in OnGUI for {state.component.GetType().Name}: {e}");
                        }
                    }
                }
            }
            finally
            {
                ProcessPendingChanges();
                s_IsUpdating = false;
            }
        }

        /// <summary>
        /// Mark a component for destruction.
        /// The component will be destroyed at the end of the frame.
        /// </summary>
        public static void MarkForDestroy(MonoBehaviour component)
        {
            if (component == null)
            {
                return;
            }

            var state = s_AllComponents.FirstOrDefault(s => s.component == component);
            if (state != null)
            {
                state.isMarkedForDestroy = true;
            }
        }

        /// <summary>
        /// Destroy all components marked for destruction.
        /// Called at the end of each frame.
        /// </summary>
        public static void DestroyComponents()
        {
            s_IsUpdating = true;

            try
            {
                var componentsToDestroy = new List<ComponentState>();

                foreach (var state in s_AllComponents)
                {
                    if (state.component == null || state.isMarkedForDestroy || ShouldDestroy(state.component))
                    {
                        componentsToDestroy.Add(state);
                    }
                }

                foreach (var state in componentsToDestroy)
                {
                    if (state.component != null)
                    {
                        try
                        {
                            // Call OnDisable if still enabled
                            if (state.component.enabled)
                            {
                                state.component.InternalOnDisable();
                            }

                            // Call OnDestroy
                            state.component.InternalOnDestroy();
                        }
                        catch (Exception e)
                        {
                            Debug.LogError($"Exception in OnDestroy for {state.component.GetType().Name}: {e}");
                        }
                    }
                }

                // Remove destroyed components
                s_AllComponents.RemoveAll(state => state.component == null || state.isMarkedForDestroy || ShouldDestroy(state.component));
            }
            finally
            {
                ProcessPendingChanges();
                s_IsUpdating = false;
            }
        }

        /// <summary>
        /// Process pending component additions and removals.
        /// </summary>
        private static void ProcessPendingChanges()
        {
            // Remove components
            foreach (var state in s_ComponentsToRemove)
            {
                s_AllComponents.Remove(state);
            }
            s_ComponentsToRemove.Clear();

            // Add components
            foreach (var state in s_ComponentsToAdd)
            {
                s_AllComponents.Add(state);
            }
            s_ComponentsToAdd.Clear();
        }

        /// <summary>
        /// Check if a component should be destroyed.
        /// Checks both C# side destruction flag and native side destruction flag.
        /// </summary>
        private static bool ShouldDestroy(MonoBehaviour component)
        {
            if (component == null)
            {
                return true;
            }

            // Check if GameObject is destroyed
            try
            {
                var gameObject = component.gameObject;
                if (gameObject == null)
                {
                    return true;
                }

                // Check native-side destruction flag via P/Invoke
                // This would check if the native GameObject has been destroyed
                return IsDestroyedNative(component);
            }
            catch
            {
                // If accessing gameObject throws, it's likely destroyed
                return true;
            }
        }

        /// <summary>
        /// Check if the native object has been destroyed.
        /// </summary>
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "MonoBehaviour_IsDestroyed")]
        private static extern bool IsDestroyedNative(MonoBehaviour component);

        /// <summary>
        /// Clear all registered components (for scene cleanup).
        /// </summary>
        public static void Clear()
        {
            s_AllComponents.Clear();
            s_ComponentsToRemove.Clear();
            s_ComponentsToAdd.Clear();
            s_HasStartedFirstFrame = false;
        }

        /// <summary>
        /// Get the number of registered components (for debugging).
        /// </summary>
        public static int GetComponentCount()
        {
            return s_AllComponents.Count;
        }
    }
}
