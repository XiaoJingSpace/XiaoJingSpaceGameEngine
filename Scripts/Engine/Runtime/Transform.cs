using System;
using System.Collections;
using System.Collections.Generic;

namespace Engine
{
    /// <summary>
    /// Position, rotation and scale of an object.
    /// Unity-compatible API with double precision support.
    /// </summary>
    public class Transform : Component, IEnumerable<Transform>
    {
        /// <summary>
        /// The position of the transform in world space.
        /// </summary>
        public Vector3 position
        {
            get => GetPositionNative(GetNativePtr());
            set => SetPositionNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// Position of the transform relative to the parent transform.
        /// </summary>
        public Vector3 localPosition
        {
            get => GetLocalPositionNative(GetNativePtr());
            set => SetLocalPositionNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// The rotation as Euler angles in degrees in world space.
        /// </summary>
        public Vector3 eulerAngles
        {
            get => GetEulerAnglesNative(GetNativePtr());
            set => SetEulerAnglesNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// The rotation as Euler angles in degrees relative to the parent transform's rotation.
        /// </summary>
        public Vector3 localEulerAngles
        {
            get => GetLocalEulerAnglesNative(GetNativePtr());
            set => SetLocalEulerAnglesNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// The rotation of the transform in world space stored as a Quaternion.
        /// </summary>
        public Quaternion rotation
        {
            get => GetRotationNative(GetNativePtr());
            set => SetRotationNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// The rotation of the transform relative to the parent transform's rotation.
        /// </summary>
        public Quaternion localRotation
        {
            get => GetLocalRotationNative(GetNativePtr());
            set => SetLocalRotationNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// The scale of the transform relative to the parent.
        /// </summary>
        public Vector3 localScale
        {
            get => GetLocalScaleNative(GetNativePtr());
            set => SetLocalScaleNative(GetNativePtr(), ref value);
        }

        /// <summary>
        /// The parent of the transform.
        /// </summary>
        public Transform parent
        {
            get
            {
                IntPtr parentPtr = GetParentNative(GetNativePtr());
                if (parentPtr == IntPtr.Zero)
                {
                    return null;
                }
                return Transform.FromNativePtr(parentPtr);
            }
            set
            {
                IntPtr parentPtr = value != null ? value.GetNativePtr() : IntPtr.Zero;
                SetParentNative(GetNativePtr(), parentPtr, true);
            }
        }

        /// <summary>
        /// The number of children the Transform has.
        /// </summary>
        public int childCount => GetChildCountNative(GetNativePtr());

        /// <summary>
        /// The forward vector of the transform in world space.
        /// </summary>
        public Vector3 forward => GetForwardNative(GetNativePtr());

        /// <summary>
        /// The right vector of the transform in world space.
        /// </summary>
        public Vector3 right => GetRightNative(GetNativePtr());

        /// <summary>
        /// The up vector of the transform in world space.
        /// </summary>
        public Vector3 up => GetUpNative(GetNativePtr());

        /// <summary>
        /// Moves the transform in the direction and distance of translation.
        /// </summary>
        public void Translate(Vector3 translation, Space relativeTo = Space.Self)
        {
            TranslateNative(GetNativePtr(), ref translation, relativeTo == Space.Self);
        }

        /// <summary>
        /// Applies a rotation of eulerAngles around the x, y and z axes.
        /// </summary>
        public void Rotate(Vector3 eulerAngles, Space relativeTo = Space.Self)
        {
            RotateNative(GetNativePtr(), ref eulerAngles, relativeTo == Space.Self);
        }

        /// <summary>
        /// Rotates the transform about axis passing through point in world coordinates by angle degrees.
        /// </summary>
        public void RotateAround(Vector3 point, Vector3 axis, float angle)
        {
            RotateAroundNative(GetNativePtr(), ref point, ref axis, angle);
        }

        /// <summary>
        /// Rotates the transform so the forward vector points at target's current position.
        /// </summary>
        public void LookAt(Transform target, Vector3 worldUp)
        {
            if (target == null)
            {
                return;
            }
            LookAtNative(GetNativePtr(), target.GetNativePtr(), ref worldUp);
        }

        /// <summary>
        /// Rotates the transform so the forward vector points at worldPosition.
        /// </summary>
        public void LookAt(Vector3 worldPosition, Vector3 worldUp)
        {
            LookAtPositionNative(GetNativePtr(), ref worldPosition, ref worldUp);
        }

        /// <summary>
        /// Rotates the transform so the forward vector points at worldPosition.
        /// </summary>
        public void LookAt(Vector3 worldPosition)
        {
            Vector3 up = Vector3.up;
            LookAtPositionNative(GetNativePtr(), ref worldPosition, ref up);
        }

        /// <summary>
        /// Returns a child transform by index.
        /// </summary>
        public Transform GetChild(int index)
        {
            IntPtr childPtr = GetChildNative(GetNativePtr(), index);
            if (childPtr == IntPtr.Zero)
            {
                return null;
            }
            return Transform.FromNativePtr(childPtr);
        }

        /// <summary>
        /// Finds a child by name and returns it.
        /// </summary>
        public Transform Find(string name)
        {
            IntPtr childPtr = FindChildNative(GetNativePtr(), name);
            if (childPtr == IntPtr.Zero)
            {
                return null;
            }
            return Transform.FromNativePtr(childPtr);
        }

        /// <summary>
        /// Sets the parent of the transform.
        /// </summary>
        public void SetParent(Transform parent, bool worldPositionStays = true)
        {
            IntPtr parentPtr = parent != null ? parent.GetNativePtr() : IntPtr.Zero;
            SetParentNative(GetNativePtr(), parentPtr, worldPositionStays);
        }

        // P/Invoke declarations
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetPosition")]
        private static extern Vector3 GetPositionNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_SetPosition")]
        private static extern void SetPositionNative(IntPtr transformPtr, ref Vector3 position);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetLocalPosition")]
        private static extern Vector3 GetLocalPositionNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_SetLocalPosition")]
        private static extern void SetLocalPositionNative(IntPtr transformPtr, ref Vector3 position);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetEulerAngles")]
        private static extern Vector3 GetEulerAnglesNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_SetEulerAngles")]
        private static extern void SetEulerAnglesNative(IntPtr transformPtr, ref Vector3 eulerAngles);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetLocalEulerAngles")]
        private static extern Vector3 GetLocalEulerAnglesNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_SetLocalEulerAngles")]
        private static extern void SetLocalEulerAnglesNative(IntPtr transformPtr, ref Vector3 eulerAngles);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetRotation")]
        private static extern Quaternion GetRotationNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_SetRotation")]
        private static extern void SetRotationNative(IntPtr transformPtr, ref Quaternion rotation);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetLocalRotation")]
        private static extern Quaternion GetLocalRotationNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_SetLocalRotation")]
        private static extern void SetLocalRotationNative(IntPtr transformPtr, ref Quaternion rotation);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetLocalScale")]
        private static extern Vector3 GetLocalScaleNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_SetLocalScale")]
        private static extern void SetLocalScaleNative(IntPtr transformPtr, ref Vector3 scale);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetParent")]
        private static extern IntPtr GetParentNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_SetParent")]
        private static extern void SetParentNative(IntPtr transformPtr, IntPtr parentPtr, bool worldPositionStays);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetChildCount")]
        private static extern int GetChildCountNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetChild")]
        private static extern IntPtr GetChildNative(IntPtr transformPtr, int index);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_Find")]
        private static extern IntPtr FindChildNative(IntPtr transformPtr, string name);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetForward")]
        private static extern Vector3 GetForwardNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetRight")]
        private static extern Vector3 GetRightNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_GetUp")]
        private static extern Vector3 GetUpNative(IntPtr transformPtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_Translate")]
        private static extern void TranslateNative(IntPtr transformPtr, ref Vector3 translation, bool localSpace);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_Rotate")]
        private static extern void RotateNative(IntPtr transformPtr, ref Vector3 eulerAngles, bool localSpace);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_RotateAround")]
        private static extern void RotateAroundNative(IntPtr transformPtr, ref Vector3 point, ref Vector3 axis, float angle);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_LookAt")]
        private static extern void LookAtNative(IntPtr transformPtr, IntPtr targetPtr, ref Vector3 worldUp);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Transform_LookAtPosition")]
        private static extern void LookAtPositionNative(IntPtr transformPtr, ref Vector3 worldPosition, ref Vector3 worldUp);

        /// <summary>
        /// Create Transform wrapper from native pointer.
        /// </summary>
        internal static Transform FromNativePtr(IntPtr ptr)
        {
            if (ptr == IntPtr.Zero)
            {
                return null;
            }

            // Create wrapper - in real implementation, this would maintain a mapping
            Transform transform = new Transform();
            transform.SetNativePtr(ptr);
            return transform;
        }

        private IntPtr GetNativePtr()
        {
            return GetNativePtrInternal(this);
        }

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Component_GetNativePtr")]
        private static extern IntPtr GetNativePtrInternal(Component component);

        /// <summary>
        /// Returns an enumerator that iterates through the children.
        /// </summary>
        public IEnumerator<Transform> GetEnumerator()
        {
            for (int i = 0; i < childCount; i++)
            {
                yield return GetChild(i);
            }
        }

        /// <summary>
        /// Returns an enumerator that iterates through the children.
        /// </summary>
        IEnumerator IEnumerable.GetEnumerator()
        {
            return GetEnumerator();
        }
    }

    /// <summary>
    /// The coordinate space in which to operate.
    /// </summary>
    public enum Space
    {
        World = 0,
        Self = 1
    }
}
