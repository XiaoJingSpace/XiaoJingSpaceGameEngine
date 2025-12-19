using System;
using System.Reflection;

namespace Engine
{
    /// <summary>
    /// Dispatches physics events to MonoBehaviour components.
    /// Called from C++ physics system.
    /// </summary>
    public static class PhysicsEventDispatcher
    {
        /// <summary>
        /// Dispatch OnCollisionEnter event to all MonoBehaviour components on a GameObject.
        /// Called from C++ PhysicsWorld via MonoRuntime.
        /// </summary>
        public static void OnCollisionEnter(IntPtr gameObjectPtr, IntPtr collisionPtr)
        {
            DispatchPhysicsEvent(gameObjectPtr, collisionPtr, "OnCollisionEnter", false);
        }
        
        /// <summary>
        /// Dispatch OnCollisionStay event to all MonoBehaviour components on a GameObject.
        /// </summary>
        public static void OnCollisionStay(IntPtr gameObjectPtr, IntPtr collisionPtr)
        {
            DispatchPhysicsEvent(gameObjectPtr, collisionPtr, "OnCollisionStay", false);
        }
        
        /// <summary>
        /// Dispatch OnCollisionExit event to all MonoBehaviour components on a GameObject.
        /// </summary>
        public static void OnCollisionExit(IntPtr gameObjectPtr, IntPtr collisionPtr)
        {
            DispatchPhysicsEvent(gameObjectPtr, collisionPtr, "OnCollisionExit", false);
        }
        
        /// <summary>
        /// Dispatch OnTriggerEnter event to all MonoBehaviour components on a GameObject.
        /// </summary>
        public static void OnTriggerEnter(IntPtr gameObjectPtr, IntPtr colliderPtr)
        {
            DispatchPhysicsEvent(gameObjectPtr, colliderPtr, "OnTriggerEnter", true);
        }
        
        /// <summary>
        /// Dispatch OnTriggerStay event to all MonoBehaviour components on a GameObject.
        /// </summary>
        public static void OnTriggerStay(IntPtr gameObjectPtr, IntPtr colliderPtr)
        {
            DispatchPhysicsEvent(gameObjectPtr, colliderPtr, "OnTriggerStay", true);
        }
        
        /// <summary>
        /// Dispatch OnTriggerExit event to all MonoBehaviour components on a GameObject.
        /// </summary>
        public static void OnTriggerExit(IntPtr gameObjectPtr, IntPtr colliderPtr)
        {
            DispatchPhysicsEvent(gameObjectPtr, colliderPtr, "OnTriggerExit", true);
        }
        
        /// <summary>
        /// Internal method to dispatch physics events to MonoBehaviour components.
        /// </summary>
        private static void DispatchPhysicsEvent(IntPtr gameObjectPtr, IntPtr dataPtr, string methodName, bool isTrigger)
        {
            if (gameObjectPtr == IntPtr.Zero)
            {
                return;
            }
            
            // Get GameObject from native pointer
            GameObject gameObject = GameObject.FromNativePtr(gameObjectPtr);
            if (gameObject == null)
            {
                return;
            }
            
            // Get all MonoBehaviour components
            MonoBehaviour[] components = gameObject.GetComponents<MonoBehaviour>();
            
            foreach (var component in components)
            {
                if (component == null || !component.enabled || !component.isActiveAndEnabled)
                {
                    continue;
                }
                
                // Get method via reflection
                Type componentType = component.GetType();
                MethodInfo method = componentType.GetMethod(methodName, BindingFlags.NonPublic | BindingFlags.Public | BindingFlags.Instance);
                
                if (method == null)
                {
                    continue; // Component doesn't have this method
                }
                
                try
                {
                    // Prepare parameters
                    object[] parameters;
                    
                    if (isTrigger)
                    {
                        // Trigger events take Collider parameter
                        Collider collider = Collider.FromNativePtr(dataPtr);
                        parameters = new object[] { collider };
                    }
                    else
                    {
                        // Collision events take Collision parameter
                        Collision collision = Collision.FromNativePtr(dataPtr);
                        parameters = new object[] { collision };
                    }
                    
                    // Invoke method
                    method.Invoke(component, parameters);
                }
                catch (Exception ex)
                {
                    Debug.LogError($"Exception in {componentType.Name}.{methodName}: {ex.Message}");
                }
            }
        }
    }
}
