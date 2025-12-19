using System;
using System.Collections;

namespace Engine
{
    /// <summary>
    /// Coroutine yield instruction base class.
    /// Unity-compatible API.
    /// </summary>
    public abstract class YieldInstruction { }

    /// <summary>
    /// Waits until the end of the frame after all cameras and GUI is rendered, just before displaying the frame on screen.
    /// </summary>
    public class WaitForEndOfFrame : YieldInstruction { }

    /// <summary>
    /// Waits until the next fixed frame rate update function.
    /// </summary>
    public class WaitForFixedUpdate : YieldInstruction { }

    /// <summary>
    /// Suspends the coroutine execution for the given amount of seconds using scaled time.
    /// </summary>
    public class WaitForSeconds : YieldInstruction
    {
        public float waitTime { get; }

        public WaitForSeconds(float seconds)
        {
            waitTime = seconds;
        }
    }

    /// <summary>
    /// Waits until the end of the frame after all cameras and GUI is rendered, just before displaying the frame on screen.
    /// </summary>
    public class WaitForSecondsRealtime : YieldInstruction
    {
        public float waitTime { get; }

        public WaitForSecondsRealtime(float seconds)
        {
            waitTime = seconds;
        }
    }

    /// <summary>
    /// Represents a coroutine.
    /// </summary>
    public class Coroutine : YieldInstruction
    {
        internal MonoBehaviour owner;
        internal IEnumerator routine;
        internal bool isRunning;

        internal Coroutine(MonoBehaviour owner, IEnumerator routine)
        {
            this.owner = owner;
            this.routine = routine;
            this.isRunning = true;
        }
    }

    /// <summary>
    /// Manages coroutine execution.
    /// Unity-compatible coroutine system.
    /// </summary>
    internal static class CoroutineManager
    {
        private class CoroutineState
        {
            public Coroutine coroutine;
            public IEnumerator enumerator;
            public YieldInstruction currentYield;
            public float waitUntilTime;
            public bool waitForFixedUpdate;
            public bool waitForEndOfFrame;
        }

        private static readonly System.Collections.Generic.List<CoroutineState> s_ActiveCoroutines = new System.Collections.Generic.List<CoroutineState>();
        private static readonly System.Collections.Generic.List<CoroutineState> s_CoroutinesToRemove = new System.Collections.Generic.List<CoroutineState>();

        /// <summary>
        /// Start a coroutine.
        /// </summary>
        public static Coroutine StartCoroutine(MonoBehaviour owner, IEnumerator routine)
        {
            if (owner == null || routine == null)
            {
                return null;
            }

            var coroutine = new Coroutine(owner, routine);
            var state = new CoroutineState
            {
                coroutine = coroutine,
                enumerator = routine,
                currentYield = null,
                waitUntilTime = 0f,
                waitForFixedUpdate = false,
                waitForEndOfFrame = false
            };

            s_ActiveCoroutines.Add(state);
            return coroutine;
        }

        /// <summary>
        /// Stop a coroutine.
        /// </summary>
        public static void StopCoroutine(Coroutine coroutine)
        {
            if (coroutine == null)
            {
                return;
            }

            coroutine.isRunning = false;
            var state = s_ActiveCoroutines.Find(s => s.coroutine == coroutine);
            if (state != null)
            {
                s_CoroutinesToRemove.Add(state);
            }
        }

        /// <summary>
        /// Stop all coroutines on a MonoBehaviour.
        /// </summary>
        public static void StopAllCoroutines(MonoBehaviour owner)
        {
            if (owner == null)
            {
                return;
            }

            foreach (var state in s_ActiveCoroutines)
            {
                if (state.coroutine.owner == owner)
                {
                    state.coroutine.isRunning = false;
                    s_CoroutinesToRemove.Add(state);
                }
            }
        }

        /// <summary>
        /// Update all active coroutines.
        /// Called from the main update loop.
        /// </summary>
        public static void UpdateCoroutines(float deltaTime, bool isFixedUpdate, bool isEndOfFrame)
        {
            // Remove stopped coroutines
            foreach (var state in s_CoroutinesToRemove)
            {
                s_ActiveCoroutines.Remove(state);
            }
            s_CoroutinesToRemove.Clear();

            // Update active coroutines
            foreach (var state in s_ActiveCoroutines)
            {
                if (!state.coroutine.isRunning || state.coroutine.owner == null)
                {
                    s_CoroutinesToRemove.Add(state);
                    continue;
                }

                // Check yield conditions
                bool canContinue = false;

                if (state.waitForFixedUpdate)
                {
                    if (isFixedUpdate)
                    {
                        canContinue = true;
                        state.waitForFixedUpdate = false;
                    }
                }
                else if (state.waitForEndOfFrame)
                {
                    if (isEndOfFrame)
                    {
                        canContinue = true;
                        state.waitForEndOfFrame = false;
                    }
                }
                else if (state.currentYield is WaitForSeconds waitForSeconds)
                {
                    if (Time.time >= state.waitUntilTime)
                    {
                        canContinue = true;
                        state.currentYield = null;
                    }
                }
                else if (state.currentYield is WaitForSecondsRealtime waitForSecondsRealtime)
                {
                    if (Time.realtimeSinceStartup >= state.waitUntilTime)
                    {
                        canContinue = true;
                        state.currentYield = null;
                    }
                }
                else if (state.currentYield == null)
                {
                    canContinue = true;
                }

                if (!canContinue)
                {
                    continue;
                }

                // Continue coroutine execution
                try
                {
                    if (!state.enumerator.MoveNext())
                    {
                        // Coroutine finished
                        state.coroutine.isRunning = false;
                        s_CoroutinesToRemove.Add(state);
                        continue;
                    }

                    var current = state.enumerator.Current;

                    // Handle yield instruction
                    if (current is WaitForEndOfFrame)
                    {
                        state.waitForEndOfFrame = true;
                        state.currentYield = current as YieldInstruction;
                    }
                    else if (current is WaitForFixedUpdate)
                    {
                        state.waitForFixedUpdate = true;
                        state.currentYield = current as YieldInstruction;
                    }
                    else if (current is WaitForSeconds waitSeconds)
                    {
                        state.waitUntilTime = Time.time + waitSeconds.waitTime;
                        state.currentYield = waitSeconds;
                    }
                    else if (current is WaitForSecondsRealtime waitRealtime)
                    {
                        state.waitUntilTime = Time.realtimeSinceStartup + waitRealtime.waitTime;
                        state.currentYield = waitRealtime;
                    }
                    else if (current is YieldInstruction)
                    {
                        state.currentYield = current as YieldInstruction;
                    }
                    else if (current != null)
                    {
                        // Unknown yield type, treat as WaitForEndOfFrame
                        state.waitForEndOfFrame = true;
                    }
                }
                catch (Exception e)
                {
                    Debug.LogError($"Exception in coroutine: {e}");
                    state.coroutine.isRunning = false;
                    s_CoroutinesToRemove.Add(state);
                }
            }
        }
    }
}
