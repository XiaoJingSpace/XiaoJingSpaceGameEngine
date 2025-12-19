using System;
using System.Runtime.InteropServices;

namespace Engine
{
    /// <summary>
    /// C# exported functions for P/Invoke from C++
    /// These functions wrap the LifecycleScheduler methods so they can be called from C++
    /// </summary>
    public static class ScriptingExports
    {
        /// <summary>
        /// Initialize all registered components (Awake + OnEnable)
        /// Called from C++ ScriptingBridge::InitializeComponents()
        /// </summary>
        public static void InitializeComponents()
        {
            try
            {
                LifecycleScheduler.InitializeComponents();
            }
            catch (Exception e)
            {
                Debug.LogError($"Exception in InitializeComponents: {e}");
            }
        }

        /// <summary>
        /// Start all registered components
        /// Called from C++ ScriptingBridge::StartComponents()
        /// </summary>
        [UnmanagedCallersOnly(EntryPoint = "Engine_LifecycleScheduler_StartComponents")]
        public static void StartComponents()
        {
            try
            {
                LifecycleScheduler.StartComponents();
            }
            catch (Exception e)
            {
                Debug.LogError($"Exception in StartComponents: {e}");
            }
        }

        /// <summary>
        /// FixedUpdate all registered components
        /// Called from C++ ScriptingBridge::FixedUpdateComponents()
        /// </summary>
        public static void FixedUpdateComponents()
        {
            try
            {
                LifecycleScheduler.FixedUpdateComponents();
            }
            catch (Exception e)
            {
                Debug.LogError($"Exception in FixedUpdateComponents: {e}");
            }
        }

        /// <summary>
        /// Update all registered components
        /// Called from C++ ScriptingBridge::UpdateComponents()
        /// </summary>
        public static void UpdateComponents()
        {
            try
            {
                LifecycleScheduler.UpdateComponents();
            }
            catch (Exception e)
            {
                Debug.LogError($"Exception in UpdateComponents: {e}");
            }
        }

        /// <summary>
        /// LateUpdate all registered components
        /// Called from C++ ScriptingBridge::LateUpdateComponents()
        /// </summary>
        public static void LateUpdateComponents()
        {
            try
            {
                LifecycleScheduler.LateUpdateComponents();
            }
            catch (Exception e)
            {
                Debug.LogError($"Exception in LateUpdateComponents: {e}");
            }
        }

        /// <summary>
        /// OnGUI for all registered components
        /// Called from C++ ScriptingBridge::OnGUIComponents()
        /// </summary>
        public static void OnGUIComponents()
        {
            try
            {
                LifecycleScheduler.OnGUIComponents();
            }
            catch (Exception e)
            {
                Debug.LogError($"Exception in OnGUIComponents: {e}");
            }
        }

        /// <summary>
        /// Destroy all components marked for destruction
        /// Called from C++ ScriptingBridge::DestroyComponents()
        /// </summary>
        public static void DestroyComponents()
        {
            try
            {
                LifecycleScheduler.DestroyComponents();
            }
            catch (Exception e)
            {
                Debug.LogError($"Exception in DestroyComponents: {e}");
            }
        }

        /// <summary>
        /// Update Time class values
        /// Called from C++ ScriptingBridge::UpdateTime()
        /// </summary>
        public static void TimeUpdate(float deltaTime, float realtimeSinceStartup)
        {
            try
            {
                Time.Update(deltaTime, realtimeSinceStartup);
            }
            catch (Exception e)
            {
                Debug.LogError($"Exception in TimeUpdate: {e}");
            }
        }
    }
}
