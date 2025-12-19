using System;

namespace Engine
{
    /// <summary>
    /// Base class for all objects that Unity can reference.
    /// Unity-compatible API.
    /// </summary>
    public class Object
    {
        private string m_Name;
        private IntPtr m_NativePtr; // Pointer to native C++ object

        /// <summary>
        /// The name of the object.
        /// </summary>
        public string name
        {
            get
            {
                if (m_Name == null && m_NativePtr != IntPtr.Zero)
                {
                    m_Name = GetNameNative(m_NativePtr);
                }
                return m_Name ?? string.Empty;
            }
            set
            {
                m_Name = value;
                if (m_NativePtr != IntPtr.Zero)
                {
                    SetNameNative(m_NativePtr, value);
                }
            }
        }

        /// <summary>
        /// Should the object be hidden, saved with the scene or modifiable by the user?
        /// </summary>
        public HideFlags hideFlags { get; set; }

        /// <summary>
        /// Returns the first active loaded object of Type type.
        /// </summary>
        public static T FindObjectOfType<T>() where T : Object
        {
            return FindObjectOfType(typeof(T)) as T;
        }

        /// <summary>
        /// Returns the first active loaded object of Type type.
        /// </summary>
        public static Object FindObjectOfType(Type type)
        {
            return FindObjectOfTypeNative(type);
        }

        /// <summary>
        /// Returns a list of all active loaded objects of Type type.
        /// </summary>
        public static T[] FindObjectsOfType<T>() where T : Object
        {
            return FindObjectsOfType(typeof(T)) as T[];
        }

        /// <summary>
        /// Returns a list of all active loaded objects of Type type.
        /// </summary>
        public static Object[] FindObjectsOfType(Type type)
        {
            return FindObjectsOfTypeNative(type);
        }

        /// <summary>
        /// Removes a gameobject, component or asset.
        /// </summary>
        public static void Destroy(Object obj, float t = 0.0f)
        {
            if (obj == null)
            {
                return;
            }

            DestroyNative(obj, t);
        }

        /// <summary>
        /// Destroys the object obj immediately.
        /// </summary>
        public static void DestroyImmediate(Object obj)
        {
            if (obj == null)
            {
                return;
            }

            DestroyImmediateNative(obj);
        }

        /// <summary>
        /// Makes the object target not be destroyed automatically when loading a new scene.
        /// </summary>
        public static void DontDestroyOnLoad(Object target)
        {
            if (target == null)
            {
                return;
            }

            DontDestroyOnLoadNative(target);
        }

        /// <summary>
        /// Clones the object original and returns the clone.
        /// </summary>
        public static T Instantiate<T>(T original) where T : Object
        {
            return Instantiate(original) as T;
        }

        /// <summary>
        /// Clones the object original and returns the clone.
        /// </summary>
        public static Object Instantiate(Object original)
        {
            if (original == null)
            {
                return null;
            }

            return InstantiateNative(original);
        }

        /// <summary>
        /// Clones the object original and returns the clone positioned at position and rotated by rotation.
        /// Uses double precision for high-precision calculations.
        /// </summary>
        public static T Instantiate<T>(T original, Vector3 position, Quaternion rotation) where T : Object
        {
            return Instantiate(original, position, rotation) as T;
        }

        /// <summary>
        /// Clones the object original and returns the clone positioned at position and rotated by rotation.
        /// Uses double precision for high-precision calculations.
        /// </summary>
        public static Object Instantiate(Object original, Vector3 position, Quaternion rotation)
        {
            if (original == null)
            {
                return null;
            }

            return InstantiateNative(original, position, rotation);
        }

        // Internal native pointer access
        internal IntPtr GetNativePtr() => m_NativePtr;
        internal void SetNativePtr(IntPtr ptr) => m_NativePtr = ptr;

        // P/Invoke declarations (to be implemented in native C++ side)
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_GetName")]
        private static extern string GetNameNative(IntPtr nativePtr);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_SetName")]
        private static extern void SetNameNative(IntPtr nativePtr, string name);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_FindObjectOfType")]
        private static extern Object FindObjectOfTypeNative(Type type);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_FindObjectsOfType")]
        private static extern Object[] FindObjectsOfTypeNative(Type type);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_Destroy")]
        private static extern void DestroyNative(Object obj, float t);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_DestroyImmediate")]
        private static extern void DestroyImmediateNative(Object obj);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_DontDestroyOnLoad")]
        private static extern void DontDestroyOnLoadNative(Object target);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_Instantiate")]
        private static extern Object InstantiateNative(Object original);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Object_InstantiateWithTransform", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
        private static extern Object InstantiateNative(Object original, Vector3 position, Quaternion rotation);
    }

    /// <summary>
    /// Controls how an object is hidden in the editor.
    /// </summary>
    public enum HideFlags
    {
        None = 0,
        HideInHierarchy = 1,
        HideInInspector = 2,
        DontSave = 4,
        NotEditable = 8,
        DontUnloadUnusedAsset = 16,
        DontSaveInBuild = 32,
        DontSaveInEditor = 64,
        HideAndDontSave = 61
    }
}
