using System;

namespace Engine
{
    /// <summary>
    /// Base class for all entities in Unity scenes.
    /// Unity-compatible API.
    /// </summary>
    public class GameObject : Object
    {
        private Transform m_Transform;
        private bool m_ActiveSelf = true;

        /// <summary>
        /// The Transform attached to this GameObject.
        /// </summary>
        public Transform transform
        {
            get
            {
                if (m_Transform == null)
                {
                    m_Transform = GetComponent<Transform>();
                }
                return m_Transform;
            }
        }

        /// <summary>
        /// The local active state of this GameObject.
        /// </summary>
        public bool activeSelf
        {
            get => m_ActiveSelf;
            private set => m_ActiveSelf = value;
        }

        /// <summary>
        /// Is the GameObject active in the scene?
        /// </summary>
        public bool activeInHierarchy
        {
            get
            {
                if (!activeSelf)
                {
                    return false;
                }

                Transform parent = transform.parent;
                while (parent != null)
                {
                    if (!parent.gameObject.activeSelf)
                    {
                        return false;
                    }
                    parent = parent.parent;
                }

                return true;
            }
        }

        /// <summary>
        /// The layer the game object is in.
        /// </summary>
        public int layer { get; set; }

        /// <summary>
        /// The tag of this game object.
        /// </summary>
        public string tag { get; set; }

        /// <summary>
        /// Creates a game object with a primitive mesh renderer and appropriate collider.
        /// </summary>
        public static GameObject CreatePrimitive(PrimitiveType type)
        {
            return CreatePrimitiveNative(type);
        }

        /// <summary>
        /// Creates a new game object.
        /// </summary>
        public static GameObject CreateGameObject(string name = "GameObject")
        {
            return CreateGameObjectNative(name);
        }

        /// <summary>
        /// Activates/Deactivates the GameObject.
        /// </summary>
        public void SetActive(bool value)
        {
            if (m_ActiveSelf == value)
            {
                return;
            }

            m_ActiveSelf = value;
            SetActiveNative(value);

            // Notify components of state change
            var components = GetComponents<MonoBehaviour>();
            foreach (var component in components)
            {
                if (value)
                {
                    component.InternalOnEnable();
                }
                else
                {
                    component.InternalOnDisable();
                }
            }
        }

        /// <summary>
        /// Returns the component of Type type if the game object has one attached, null if it doesn't.
        /// </summary>
        public T GetComponent<T>() where T : Component
        {
            return GetComponent(typeof(T)) as T;
        }

        /// <summary>
        /// Returns the component of Type type if the game object has one attached, null if it doesn't.
        /// </summary>
        public Component GetComponent(Type type)
        {
            return GetComponentNative(type);
        }

        /// <summary>
        /// Returns all components of Type type in the GameObject.
        /// </summary>
        public T[] GetComponents<T>() where T : Component
        {
            var components = GetComponentsNative(typeof(T));
            var result = new T[components.Length];
            for (int i = 0; i < components.Length; i++)
            {
                result[i] = components[i] as T;
            }
            return result;
        }

        /// <summary>
        /// Returns the component of Type type in the GameObject or any of its children using depth first search.
        /// </summary>
        public T GetComponentInChildren<T>() where T : Component
        {
            // First check self
            var component = GetComponent<T>();
            if (component != null)
            {
                return component;
            }

            // Then check children
            foreach (Transform child in transform)
            {
                component = child.gameObject.GetComponentInChildren<T>();
                if (component != null)
                {
                    return component;
                }
            }

            return null;
        }

        /// <summary>
        /// Returns all components of Type type in the GameObject or any of its children.
        /// </summary>
        public T[] GetComponentsInChildren<T>() where T : Component
        {
            var list = new System.Collections.Generic.List<T>();

            // Add self
            var selfComponents = GetComponents<T>();
            list.AddRange(selfComponents);

            // Add children
            foreach (Transform child in transform)
            {
                var childComponents = child.gameObject.GetComponentsInChildren<T>();
                list.AddRange(childComponents);
            }

            return list.ToArray();
        }

        /// <summary>
        /// Returns the component of Type type in the GameObject or any of its parents.
        /// </summary>
        public T GetComponentInParent<T>() where T : Component
        {
            // Check self
            var component = GetComponent<T>();
            if (component != null)
            {
                return component;
            }

            // Check parent
            if (transform.parent != null)
            {
                return transform.parent.gameObject.GetComponentInParent<T>();
            }

            return null;
        }

        /// <summary>
        /// Adds a component class named className to the game object.
        /// </summary>
        public Component AddComponent(Type componentType)
        {
            if (componentType == null || !typeof(Component).IsAssignableFrom(componentType))
            {
                throw new ArgumentException($"Type {componentType} is not a Component");
            }

            return AddComponentNative(componentType);
        }

        /// <summary>
        /// Adds a component class of type T to the game object.
        /// </summary>
        public T AddComponent<T>() where T : Component
        {
            return AddComponent(typeof(T)) as T;
        }

        /// <summary>
        /// Is this game object tagged with tag?
        /// </summary>
        public bool CompareTag(string tag)
        {
            return this.tag == tag;
        }

        /// <summary>
        /// Finds a GameObject by name and returns it.
        /// </summary>
        public static GameObject Find(string name)
        {
            return FindNative(name);
        }

        /// <summary>
        /// Returns one active GameObject tagged tag. Returns null if no GameObject was found.
        /// </summary>
        public static GameObject FindGameObjectWithTag(string tag)
        {
            return FindGameObjectWithTagNative(tag);
        }

        /// <summary>
        /// Returns a list of active GameObjects tagged tag. Returns empty array if no GameObject was found.
        /// </summary>
        public static GameObject[] FindGameObjectsWithTag(string tag)
        {
            return FindGameObjectsWithTagNative(tag);
        }

        /// <summary>
        /// Returns one active GameObject tagged tag. Returns null if no GameObject was found.
        /// </summary>
        public static GameObject FindWithTag(string tag)
        {
            return FindGameObjectWithTag(tag);
        }

        // P/Invoke declarations
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_CreatePrimitive")]
        private static extern GameObject CreatePrimitiveNative(PrimitiveType type);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_Create")]
        private static extern GameObject CreateGameObjectNative(string name);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_SetActive")]
        private static extern void SetActiveNative(bool value);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_GetComponent")]
        private static extern Component GetComponentNative(Type type);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_GetComponents")]
        private static extern Component[] GetComponentsNative(Type type);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_AddComponent")]
        private static extern Component AddComponentNative(Type componentType);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_Find")]
        private static extern GameObject FindNative(string name);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_FindGameObjectWithTag")]
        private static extern GameObject FindGameObjectWithTagNative(string tag);

        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_FindGameObjectsWithTag")]
        private static extern GameObject[] FindGameObjectsWithTagNative(string tag);
        
        /// <summary>
        /// Create GameObject wrapper from native pointer.
        /// Called from C++ physics system.
        /// </summary>
        internal static GameObject FromNativePtr(IntPtr ptr)
        {
            if (ptr == IntPtr.Zero)
            {
                return null;
            }
            
            // Use P/Invoke to get GameObject from native pointer
            GameObject gameObject = FromNativePtrNative(ptr);
            if (gameObject != null)
            {
                gameObject.SetNativePtr(ptr);
            }
            return gameObject;
        }
        
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "GameObject_FromNativePtr")]
        private static extern GameObject FromNativePtrNative(IntPtr ptr);
    }

    /// <summary>
    /// The various primitives that can be created using GameObject.CreatePrimitive.
    /// </summary>
    public enum PrimitiveType
    {
        Sphere = 0,
        Capsule = 1,
        Cylinder = 2,
        Cube = 3,
        Plane = 4,
        Quad = 5
    }
}
