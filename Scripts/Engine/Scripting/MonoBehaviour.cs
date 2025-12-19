using System;
using System.Collections;

namespace Engine
{
    /// <summary>
    /// MonoBehaviour is the base class from which every Unity script derives.
    /// Unity-compatible API with full lifecycle support.
    /// </summary>
    public class MonoBehaviour : Component
    {
        private bool m_Enabled = true;
        private bool m_IsDestroyed = false;

        /// <summary>
        /// Constructor. Automatically registers this MonoBehaviour with the lifecycle scheduler.
        /// </summary>
        public MonoBehaviour()
        {
            // Automatically register with lifecycle scheduler
            LifecycleScheduler.RegisterComponent(this);
        }

        /// <summary>
        /// Enabled Behaviours are Updated, disabled Behaviours are not.
        /// </summary>
        public bool enabled
        {
            get => m_Enabled;
            set
            {
                if (m_Enabled != value)
                {
                    m_Enabled = value;
                    if (value)
                    {
                        OnEnable();
                    }
                    else
                    {
                        OnDisable();
                    }
                }
            }
        }

        /// <summary>
        /// Has the Behaviour had enabled called.
        /// </summary>
        public bool isActiveAndEnabled => enabled && gameObject.activeInHierarchy;

        // ========== Lifecycle Methods (Unity Order) ==========

        /// <summary>
        /// Awake is called when the script instance is being loaded.
        /// Called before Start, and only once per script instance.
        /// </summary>
        protected virtual void Awake() { }

        /// <summary>
        /// This function is called when the object becomes enabled and active.
        /// Called after Awake, and every time the object is enabled.
        /// </summary>
        protected virtual void OnEnable() { }

        /// <summary>
        /// Start is called before the first frame update only if the script instance is enabled.
        /// Called after Awake and OnEnable, but only once per script instance.
        /// </summary>
        protected virtual void Start() { }

        /// <summary>
        /// FixedUpdate is called at a fixed interval, independent of frame rate.
        /// Used for physics calculations.
        /// </summary>
        protected virtual void FixedUpdate() { }

        /// <summary>
        /// Update is called once per frame.
        /// </summary>
        protected virtual void Update() { }

        /// <summary>
        /// LateUpdate is called after all Update functions have been called.
        /// </summary>
        protected virtual void LateUpdate() { }

        /// <summary>
        /// OnGUI is called for rendering and handling GUI events.
        /// </summary>
        protected virtual void OnGUI() { }

        /// <summary>
        /// This function is called when the behaviour becomes disabled or inactive.
        /// </summary>
        protected virtual void OnDisable() { }

        /// <summary>
        /// This function is called when the MonoBehaviour will be destroyed.
        /// </summary>
        protected virtual void OnDestroy() { }

        // ========== Physics Events ==========

        /// <summary>
        /// OnTriggerEnter is called when the Collider other enters the trigger.
        /// </summary>
        protected virtual void OnTriggerEnter(Collider other) { }

        /// <summary>
        /// OnTriggerExit is called when the Collider other has stopped touching the trigger.
        /// </summary>
        protected virtual void OnTriggerExit(Collider other) { }

        /// <summary>
        /// OnTriggerStay is called once per frame for every Collider other that is touching the trigger.
        /// </summary>
        protected virtual void OnTriggerStay(Collider other) { }

        /// <summary>
        /// OnCollisionEnter is called when this collider/rigidbody has begun touching another rigidbody/collider.
        /// </summary>
        protected virtual void OnCollisionEnter(Collision collision) { }

        /// <summary>
        /// OnCollisionExit is called when this collider/rigidbody has stopped touching another rigidbody/collider.
        /// </summary>
        protected virtual void OnCollisionExit(Collision collision) { }

        /// <summary>
        /// OnCollisionStay is called once per frame for every collider/rigidbody that is touching rigidbody/collider.
        /// </summary>
        protected virtual void OnCollisionStay(Collision collision) { }

        // ========== Coroutine Methods ==========

        /// <summary>
        /// Starts a coroutine.
        /// </summary>
        public Coroutine StartCoroutine(IEnumerator routine)
        {
            if (routine == null)
            {
                throw new ArgumentNullException(nameof(routine));
            }

            return CoroutineManager.StartCoroutine(this, routine);
        }

        /// <summary>
        /// Starts a coroutine named methodName.
        /// </summary>
        public Coroutine StartCoroutine(string methodName)
        {
            if (string.IsNullOrEmpty(methodName))
            {
                throw new ArgumentNullException(nameof(methodName));
            }

            var method = GetType().GetMethod(methodName, 
                System.Reflection.BindingFlags.NonPublic | 
                System.Reflection.BindingFlags.Public | 
                System.Reflection.BindingFlags.Instance);

            if (method == null || !typeof(IEnumerator).IsAssignableFrom(method.ReturnType))
            {
                throw new ArgumentException($"Method '{methodName}' not found or does not return IEnumerator");
            }

            var routine = (IEnumerator)method.Invoke(this, null);
            return StartCoroutine(routine);
        }

        /// <summary>
        /// Stops the first coroutine named methodName, or the coroutine stored in routine running on this behaviour.
        /// </summary>
        public void StopCoroutine(Coroutine routine)
        {
            if (routine == null)
            {
                return;
            }

            CoroutineManager.StopCoroutine(routine);
        }

        /// <summary>
        /// Stops all coroutines running on this behaviour.
        /// </summary>
        public void StopAllCoroutines()
        {
            CoroutineManager.StopAllCoroutines(this);
        }

        // ========== Internal Lifecycle Management ==========

        internal void InternalAwake()
        {
            if (!m_IsDestroyed)
            {
                Awake();
            }
        }

        internal void InternalOnEnable()
        {
            if (enabled && !m_IsDestroyed)
            {
                OnEnable();
            }
        }

        internal void InternalStart()
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                Start();
            }
        }

        internal void InternalFixedUpdate()
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                FixedUpdate();
            }
        }

        internal void InternalUpdate()
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                Update();
            }
        }

        internal void InternalLateUpdate()
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                LateUpdate();
            }
        }

        internal void InternalOnGUI()
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                OnGUI();
            }
        }

        internal void InternalOnDisable()
        {
            if (!m_IsDestroyed)
            {
                OnDisable();
            }
        }

        internal void InternalOnDestroy()
        {
            if (!m_IsDestroyed)
            {
                m_IsDestroyed = true;
                StopAllCoroutines();
                OnDestroy();
            }
        }

        // Physics event handlers (called from native side)
        internal void InternalOnTriggerEnter(Collider other)
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                OnTriggerEnter(other);
            }
        }

        internal void InternalOnTriggerExit(Collider other)
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                OnTriggerExit(other);
            }
        }

        internal void InternalOnTriggerStay(Collider other)
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                OnTriggerStay(other);
            }
        }

        internal void InternalOnCollisionEnter(Collision collision)
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                OnCollisionEnter(collision);
            }
        }

        internal void InternalOnCollisionExit(Collision collision)
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                OnCollisionExit(collision);
            }
        }

        internal void InternalOnCollisionStay(Collision collision)
        {
            if (enabled && isActiveAndEnabled && !m_IsDestroyed)
            {
                OnCollisionStay(collision);
            }
        }
    }
}
