using System;

namespace Engine
{
    /// <summary>
    /// Control of an object's position through physics simulation.
    /// Unity-compatible API.
    /// </summary>
    public class Rigidbody : Component
    {
        /// <summary>
        /// The mass of the rigidbody.
        /// </summary>
        // Note: In a real implementation, nativePtr would be stored in Component base class
        private IntPtr GetNativePtr()
        {
            return GetNativePtrInternal(this);
        }

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Component_GetNativePtr")]
        private static extern IntPtr GetNativePtrInternal(Component component);

        public float mass
        {
            get => GetMassNative(GetNativePtr());
            set => SetMassNative(GetNativePtr(), value);
        }

        /// <summary>
        /// The drag of the object.
        /// </summary>
        public float drag
        {
            get => GetDragNative(GetNativePtr());
            set => SetDragNative(GetNativePtr(), value);
        }

        /// <summary>
        /// The angular drag of the object.
        /// </summary>
        public float angularDrag
        {
            get => GetAngularDragNative(GetNativePtr());
            set => SetAngularDragNative(GetNativePtr(), value);
        }

        /// <summary>
        /// Controls whether physics affects the rigidbody.
        /// </summary>
        public bool isKinematic
        {
            get => GetIsKinematicNative(GetNativePtr());
            set => SetIsKinematicNative(GetNativePtr(), value);
        }

        /// <summary>
        /// The velocity vector of the rigidbody.
        /// </summary>
        public Vector3 velocity
        {
            get => GetVelocityNative(GetNativePtr());
            set => SetVelocityNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// The angular velocity vector of the rigidbody.
        /// </summary>
        public Vector3 angularVelocity
        {
            get => GetAngularVelocityNative(GetNativePtr());
            set => SetAngularVelocityNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// Adds a force to the Rigidbody.
        /// </summary>
        public void AddForce(Vector3 force, ForceMode mode = ForceMode.Force)
        {
            AddForceNative(GetNativePtr(), ref force, (int)mode);
        }

        /// <summary>
        /// Adds a torque to the rigidbody.
        /// </summary>
        public void AddTorque(Vector3 torque, ForceMode mode = ForceMode.Force)
        {
            AddTorqueNative(GetNativePtr(), ref torque, (int)mode);
        }

        // P/Invoke declarations
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_GetMass")]
        private static extern float GetMassNative(IntPtr rbPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_SetMass")]
        private static extern void SetMassNative(IntPtr rbPtr, float mass);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_GetDrag")]
        private static extern float GetDragNative(IntPtr rbPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_SetDrag")]
        private static extern void SetDragNative(IntPtr rbPtr, float drag);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_GetAngularDrag")]
        private static extern float GetAngularDragNative(IntPtr rbPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_SetAngularDrag")]
        private static extern void SetAngularDragNative(IntPtr rbPtr, float angularDrag);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_GetIsKinematic")]
        private static extern bool GetIsKinematicNative(IntPtr rbPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_SetIsKinematic")]
        private static extern void SetIsKinematicNative(IntPtr rbPtr, bool isKinematic);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_GetVelocity")]
        private static extern Vector3 GetVelocityNative(IntPtr rbPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_SetVelocity")]
        private static extern void SetVelocityNative(IntPtr rbPtr, ref Vector3 velocity);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_GetAngularVelocity")]
        private static extern Vector3 GetAngularVelocityNative(IntPtr rbPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_SetAngularVelocity")]
        private static extern void SetAngularVelocityNative(IntPtr rbPtr, ref Vector3 angularVelocity);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_AddForce")]
        private static extern void AddForceNative(IntPtr rbPtr, ref Vector3 force, int mode);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Rigidbody_AddTorque")]
        private static extern void AddTorqueNative(IntPtr rbPtr, ref Vector3 torque, int mode);

        internal static Rigidbody FromNativePtr(IntPtr ptr)
        {
            if (ptr == IntPtr.Zero)
            {
                return null;
            }
            // Note: In a real implementation, Component would store the native pointer
            // and FromNativePtr would retrieve the existing wrapper or create a new one
            return new Rigidbody();
        }
    }

    /// <summary>
    /// Option for how to apply a force using Rigidbody.AddForce.
    /// </summary>
    public enum ForceMode
    {
        /// <summary>
        /// Add a continuous force to the rigidbody, using its mass.
        /// </summary>
        Force = 0,

        /// <summary>
        /// Add a continuous acceleration to the rigidbody, ignoring its mass.
        /// </summary>
        Acceleration = 1,

        /// <summary>
        /// Add an instant force impulse to the rigidbody, using its mass.
        /// </summary>
        Impulse = 2,

        /// <summary>
        /// Add an instant velocity change to the rigidbody, ignoring its mass.
        /// </summary>
        VelocityChange = 3
    }
}
