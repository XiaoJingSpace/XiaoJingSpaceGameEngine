using System;

namespace Engine
{
    /// <summary>
    /// Base class for all components in the engine.
    /// Unity-compatible API.
    /// </summary>
    public class Component : Object
    {
        private GameObject m_GameObject;
        private Transform m_Transform;

        /// <summary>
        /// The GameObject this component is attached to.
        /// </summary>
        public GameObject gameObject
        {
            get
            {
                if (m_GameObject == null)
                {
                    m_GameObject = GetGameObjectInternal();
                }
                return m_GameObject;
            }
        }

        /// <summary>
        /// The Transform attached to this GameObject.
        /// </summary>
        public Transform transform
        {
            get
            {
                if (m_Transform == null)
                {
                    m_Transform = gameObject.transform;
                }
                return m_Transform;
            }
        }

        /// <summary>
        /// The tag of this game object.
        /// </summary>
        public string tag
        {
            get => gameObject.tag;
            set => gameObject.tag = value;
        }

        /// <summary>
        /// Returns the component of Type type if the game object has one attached, null if it doesn't.
        /// </summary>
        public T GetComponent<T>() where T : Component
        {
            return gameObject.GetComponent<T>();
        }

        /// <summary>
        /// Returns the component of Type type if the game object has one attached, null if it doesn't.
        /// </summary>
        public Component GetComponent(Type type)
        {
            return gameObject.GetComponent(type);
        }

        /// <summary>
        /// Returns all components of Type type in the GameObject.
        /// </summary>
        public T[] GetComponents<T>() where T : Component
        {
            return gameObject.GetComponents<T>();
        }

        /// <summary>
        /// Returns the component of Type type in the GameObject or any of its children using depth first search.
        /// </summary>
        public T GetComponentInChildren<T>() where T : Component
        {
            return gameObject.GetComponentInChildren<T>();
        }

        /// <summary>
        /// Returns the component of Type type in the GameObject or any of its parents.
        /// </summary>
        public T GetComponentInParent<T>() where T : Component
        {
            return gameObject.GetComponentInParent<T>();
        }

        // Internal method to get GameObject from native side
        internal virtual GameObject GetGameObjectInternal()
        {
            return GetGameObjectNative();
        }

        // P/Invoke to native C++ engine
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Component_GetGameObject")]
        private static extern GameObject GetGameObjectNative();
    }
}
