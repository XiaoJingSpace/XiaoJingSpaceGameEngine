using System;

namespace Engine
{
    /// <summary>
    /// Base class for all colliders.
    /// Unity-compatible API.
    /// </summary>
    public class Collider : Component
    {
        /// <summary>
        /// Is the collider a trigger?
        /// </summary>
        public bool isTrigger
        {
            get => GetIsTriggerNative(GetNativePtr());
            set => SetIsTriggerNative(GetNativePtr(), value);
        }

        /// <summary>
        /// The center of the collider in local space.
        /// </summary>
        public Vector3 center
        {
            get => GetCenterNative(GetNativePtr());
            set => SetCenterNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// The attached rigidbody (if any).
        /// </summary>
        public Rigidbody attachedRigidbody
        {
            get
            {
                IntPtr rbPtr = GetAttachedRigidbodyNative(GetNativePtr());
                if (rbPtr == IntPtr.Zero)
                {
                    return null;
                }
                return Rigidbody.FromNativePtr(rbPtr);
            }
        }

        // P/Invoke declarations
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Collider_GetIsTrigger")]
        private static extern bool GetIsTriggerNative(IntPtr colliderPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Collider_SetIsTrigger")]
        private static extern void SetIsTriggerNative(IntPtr colliderPtr, bool isTrigger);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Collider_GetCenter")]
        private static extern Vector3 GetCenterNative(IntPtr colliderPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Collider_SetCenter")]
        private static extern void SetCenterNative(IntPtr colliderPtr, ref Vector3 center);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Collider_GetAttachedRigidbody")]
        private static extern IntPtr GetAttachedRigidbodyNative(IntPtr colliderPtr);

        // Note: In a real implementation, nativePtr would be stored in Component base class
        // For now, we'll get it from the component via P/Invoke
        private IntPtr GetNativePtr()
        {
            return GetNativePtrInternal(this);
        }

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Component_GetNativePtr")]
        private static extern IntPtr GetNativePtrInternal(Component component);

        internal static Collider FromNativePtr(IntPtr ptr)
        {
            if (ptr == IntPtr.Zero)
            {
                return null;
            }

            // Create wrapper - in real implementation, this would maintain a mapping
            Collider collider = new Collider();
            // Note: We need to set the native pointer somehow
            // This is a simplified version - Component should store nativePtr
            return collider;
        }
    }
}
