using System;
using System.Runtime.InteropServices;
using System.Collections.Generic;

namespace Engine
{
    /// <summary>
    /// Global physics queries and settings.
    /// Unity-compatible API.
    /// </summary>
    public static class Physics
    {
        // P/Invoke declarations for C++ PhysicsQueries methods
        [DllImport("GameEngine", EntryPoint = "Physics_Raycast")]
        private static extern bool RaycastNative(
            ref Vector3 origin,
            ref Vector3 direction,
            out RaycastHit hit,
            float maxDistance);

        [DllImport("GameEngine", EntryPoint = "Physics_RaycastAll")]
        private static extern int RaycastAllNative(
            ref Vector3 origin,
            ref Vector3 direction,
            float maxDistance,
            IntPtr hitsBuffer,
            int maxHits);

        [DllImport("GameEngine", EntryPoint = "Physics_OverlapSphere")]
        private static extern int OverlapSphereNative(
            ref Vector3 position,
            float radius,
            IntPtr gameObjectsBuffer,
            int maxObjects);

        [DllImport("GameEngine", EntryPoint = "Physics_OverlapBox")]
        private static extern int OverlapBoxNative(
            ref Vector3 center,
            ref Vector3 halfExtents,
            IntPtr gameObjectsBuffer,
            int maxObjects);

        [DllImport("GameEngine", EntryPoint = "Physics_CheckSphere")]
        private static extern bool CheckSphereNative(ref Vector3 position, float radius);

        [DllImport("GameEngine", EntryPoint = "Physics_CheckBox")]
        private static extern bool CheckBoxNative(ref Vector3 center, ref Vector3 halfExtents);

        [DllImport("GameEngine", EntryPoint = "GameObject_FromNativePtr")]
        private static extern GameObject GetGameObjectFromPtr(IntPtr ptr);

        /// <summary>
        /// Casts a ray against all colliders in the scene.
        /// </summary>
        public static bool Raycast(Vector3 origin, Vector3 direction, out RaycastHit hitInfo, float maxDistance = Mathf.Infinity)
        {
            return RaycastNative(ref origin, ref direction, out hitInfo, maxDistance);
        }

        /// <summary>
        /// Casts a ray against all colliders in the scene and returns all hits.
        /// </summary>
        public static RaycastHit[] RaycastAll(Vector3 origin, Vector3 direction, float maxDistance = Mathf.Infinity)
        {
            // Allocate buffer for hits (max 256 hits)
            const int maxHits = 256;
            int structSize = Marshal.SizeOf<RaycastHit>();
            IntPtr buffer = Marshal.AllocHGlobal(structSize * maxHits);

            try
            {
                int hitCount = RaycastAllNative(ref origin, ref direction, maxDistance, buffer, maxHits);
                
                if (hitCount <= 0)
                {
                    return new RaycastHit[0];
                }

                RaycastHit[] hits = new RaycastHit[hitCount];
                for (int i = 0; i < hitCount; i++)
                {
                    IntPtr ptr = IntPtr.Add(buffer, structSize * i);
                    hits[i] = Marshal.PtrToStructure<RaycastHit>(ptr);
                }

                return hits;
            }
            finally
            {
                Marshal.FreeHGlobal(buffer);
            }
        }

        /// <summary>
        /// Returns an array with all colliders touching or inside the sphere.
        /// </summary>
        public static Collider[] OverlapSphere(Vector3 position, float radius)
        {
            // Allocate buffer for GameObjects (max 256 objects)
            const int maxObjects = 256;
            IntPtr buffer = Marshal.AllocHGlobal(IntPtr.Size * maxObjects);

            try
            {
                int count = OverlapSphereNative(ref position, radius, buffer, maxObjects);
                
                if (count <= 0)
                {
                    return new Collider[0];
                }

                Collider[] colliders = new Collider[count];
                for (int i = 0; i < count; i++)
                {
                    IntPtr gameObjectPtr = Marshal.ReadIntPtr(IntPtr.Add(buffer, IntPtr.Size * i));
                    // Note: GameObject.FromNativePtr needs to be implemented
                    // For now, we'll need to get the GameObject wrapper from native pointer
                    GameObject gameObject = GetGameObjectFromPtr(gameObjectPtr);
                    if (gameObject != null)
                    {
                        colliders[i] = gameObject.GetComponent<Collider>();
                    }
                }

                return colliders;
            }
            finally
            {
                Marshal.FreeHGlobal(buffer);
            }
        }

        /// <summary>
        /// Returns an array with all colliders touching or inside the box.
        /// </summary>
        public static Collider[] OverlapBox(Vector3 center, Vector3 halfExtents)
        {
            // Allocate buffer for GameObjects (max 256 objects)
            const int maxObjects = 256;
            IntPtr buffer = Marshal.AllocHGlobal(IntPtr.Size * maxObjects);

            try
            {
                int count = OverlapBoxNative(ref center, ref halfExtents, buffer, maxObjects);
                
                if (count <= 0)
                {
                    return new Collider[0];
                }

                Collider[] colliders = new Collider[count];
                for (int i = 0; i < count; i++)
                {
                    IntPtr gameObjectPtr = Marshal.ReadIntPtr(IntPtr.Add(buffer, IntPtr.Size * i));
                    // Note: GameObject.FromNativePtr needs to be implemented
                    // For now, we'll need to get the GameObject wrapper from native pointer
                    GameObject gameObject = GetGameObjectFromPtr(gameObjectPtr);
                    if (gameObject != null)
                    {
                        colliders[i] = gameObject.GetComponent<Collider>();
                    }
                }

                return colliders;
            }
            finally
            {
                Marshal.FreeHGlobal(buffer);
            }
        }

        /// <summary>
        /// Returns true if there are any colliders touching or inside the sphere.
        /// </summary>
        public static bool CheckSphere(Vector3 position, float radius)
        {
            return CheckSphereNative(ref position, radius);
        }

        /// <summary>
        /// Returns true if there are any colliders touching or inside the box.
        /// </summary>
        public static bool CheckBox(Vector3 center, Vector3 halfExtents)
        {
            return CheckBoxNative(ref center, ref halfExtents);
        }
    }
}
