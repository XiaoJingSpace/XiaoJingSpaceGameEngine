using System;
using System.Runtime.InteropServices;

namespace Engine
{
    /// <summary>
    /// Structure used to get information back from a raycast.
    /// Unity-compatible API.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    public struct RaycastHit
    {
        /// <summary>
        /// The GameObject that was hit.
        /// </summary>
        public GameObject gameObject;

        /// <summary>
        /// The point in world space where the ray hit the collider's surface.
        /// </summary>
        public Vector3 point;

        /// <summary>
        /// The normal of the surface the ray hit.
        /// </summary>
        public Vector3 normal;

        /// <summary>
        /// The distance from the ray's origin to the impact point.
        /// </summary>
        public float distance;

        /// <summary>
        /// The Collider that was hit.
        /// </summary>
        public Collider collider
        {
            get
            {
                if (gameObject != null)
                {
                    return gameObject.GetComponent<Collider>();
                }
                return null;
            }
        }
    }
}
