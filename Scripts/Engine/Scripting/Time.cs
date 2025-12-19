using System;

namespace Engine
{
    /// <summary>
    /// The interface to get time information from Unity.
    /// Unity-compatible API.
    /// </summary>
    public static class Time
    {
        private static float s_TimeScale = 1.0f;
        private static float s_DeltaTime = 0.0f;
        private static float s_FixedDeltaTime = 0.02f; // Default 50Hz
        private static float s_UnscaledDeltaTime = 0.0f;
        private static float s_Time = 0.0f;
        private static float s_UnscaledTime = 0.0f;
        private static float s_RealtimeSinceStartup = 0.0f;
        private static int s_FrameCount = 0;
        private static float s_SmoothDeltaTime = 0.0f;
        private static int s_CaptureFramerate = 0;

        /// <summary>
        /// The scale at which time is passing. This can be used for slow motion effects.
        /// </summary>
        public static float timeScale
        {
            get => s_TimeScale;
            set => s_TimeScale = Math.Max(0.0f, value);
        }

        /// <summary>
        /// The time in seconds it took to complete the last frame (Read Only).
        /// </summary>
        public static float deltaTime => s_DeltaTime;

        /// <summary>
        /// The interval in seconds at which physics and other fixed frame rate updates are performed.
        /// </summary>
        public static float fixedDeltaTime
        {
            get => s_FixedDeltaTime;
            set => s_FixedDeltaTime = Math.Max(0.0f, value);
        }

        /// <summary>
        /// The timeScale-independent time in seconds it took to complete the last frame (Read Only).
        /// </summary>
        public static float unscaledDeltaTime => s_UnscaledDeltaTime;

        /// <summary>
        /// The time at the beginning of this frame (Read Only). This is the time in seconds since the start of the game.
        /// </summary>
        public static float time => s_Time;

        /// <summary>
        /// The timeScale-independent time at the beginning of this frame (Read Only). This is the time in seconds since the start of the game.
        /// </summary>
        public static float unscaledTime => s_UnscaledTime;

        /// <summary>
        /// The real time in seconds since the game started (Read Only).
        /// </summary>
        public static float realtimeSinceStartup => s_RealtimeSinceStartup;

        /// <summary>
        /// The total number of frames that have passed (Read Only).
        /// </summary>
        public static int frameCount => s_FrameCount;

        /// <summary>
        /// A smoothed out Time.deltaTime (Read Only).
        /// </summary>
        public static float smoothDeltaTime => s_SmoothDeltaTime;

        /// <summary>
        /// Slows game playback time to allow screenshots to be taken between frames.
        /// </summary>
        public static int captureFramerate
        {
            get => s_CaptureFramerate;
            set => s_CaptureFramerate = Math.Max(0, value);
        }

        /// <summary>
        /// The time the latest FixedUpdate has started (Read Only). This is the time in seconds since the start of the game.
        /// </summary>
        public static float fixedTime => s_Time; // Simplified: same as time for now

        /// <summary>
        /// The timeScale-independent time the latest FixedUpdate has started (Read Only).
        /// </summary>
        public static float fixedUnscaledTime => s_UnscaledTime; // Simplified: same as unscaledTime for now

        // Internal methods called by the engine
        internal static void Update(float deltaTime, float realtimeSinceStartup)
        {
            s_UnscaledDeltaTime = deltaTime;
            s_DeltaTime = deltaTime * s_TimeScale;
            s_UnscaledTime += s_UnscaledDeltaTime;
            s_Time += s_DeltaTime;
            s_RealtimeSinceStartup = realtimeSinceStartup;
            s_FrameCount++;

            // Calculate smooth delta time (exponential moving average)
            if (s_FrameCount == 1)
            {
                s_SmoothDeltaTime = s_DeltaTime;
            }
            else
            {
                s_SmoothDeltaTime = s_SmoothDeltaTime * 0.8f + s_DeltaTime * 0.2f;
            }
        }

        // P/Invoke to native C++ engine (called from C++ TimeManager)
        [System.Runtime.InteropServices.DllImport("GameEngine", EntryPoint = "Time_Update")]
        internal static extern void UpdateNative(float deltaTime, float realtimeSinceStartup);

        internal static void Reset()
        {
            s_Time = 0.0f;
            s_UnscaledTime = 0.0f;
            s_RealtimeSinceStartup = 0.0f;
            s_FrameCount = 0;
            s_DeltaTime = 0.0f;
            s_UnscaledDeltaTime = 0.0f;
            s_SmoothDeltaTime = 0.0f;
        }
    }
}
