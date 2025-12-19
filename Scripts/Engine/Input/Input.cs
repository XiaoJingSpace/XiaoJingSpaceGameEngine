using System;
using System.Runtime.InteropServices;

namespace Engine
{
    /// <summary>
    /// Unity-style Input class for keyboard, mouse, and gamepad input
    /// </summary>
    public static class Input
    {
        private const string DllName = "GameEngine";

        // ========== Keyboard Input ==========

        [DllImport(DllName, EntryPoint = "Input_GetKey")]
        private static extern bool GetKeyNative(int key);

        [DllImport(DllName, EntryPoint = "Input_GetKeyDown")]
        private static extern bool GetKeyDownNative(int key);

        [DllImport(DllName, EntryPoint = "Input_GetKeyUp")]
        private static extern bool GetKeyUpNative(int key);

        /// <summary>
        /// Returns true while the user is holding down the key identified by name.
        /// </summary>
        public static bool GetKey(KeyCode key)
        {
            return GetKeyNative((int)key);
        }

        /// <summary>
        /// Returns true during the frame the user starts pressing down the key identified by name.
        /// </summary>
        public static bool GetKeyDown(KeyCode key)
        {
            return GetKeyDownNative((int)key);
        }

        /// <summary>
        /// Returns true during the frame the user releases the key identified by name.
        /// </summary>
        public static bool GetKeyUp(KeyCode key)
        {
            return GetKeyUpNative((int)key);
        }

        // ========== Mouse Input ==========

        [DllImport(DllName, EntryPoint = "Input_GetMouseButton")]
        private static extern bool GetMouseButtonNative(int button);

        [DllImport(DllName, EntryPoint = "Input_GetMouseButtonDown")]
        private static extern bool GetMouseButtonDownNative(int button);

        [DllImport(DllName, EntryPoint = "Input_GetMouseButtonUp")]
        private static extern bool GetMouseButtonUpNative(int button);

        [DllImport(DllName, EntryPoint = "Input_GetMousePosition")]
        private static extern void GetMousePositionNative(out double x, out double y);

        [DllImport(DllName, EntryPoint = "Input_GetMouseScrollDelta")]
        private static extern void GetMouseScrollDeltaNative(out double x, out double y);

        /// <summary>
        /// Returns whether the given mouse button is held down.
        /// </summary>
        public static bool GetMouseButton(int button)
        {
            return GetMouseButtonNative(button);
        }

        /// <summary>
        /// Returns true during the frame the user pressed the given mouse button.
        /// </summary>
        public static bool GetMouseButtonDown(int button)
        {
            return GetMouseButtonDownNative(button);
        }

        /// <summary>
        /// Returns true during the frame the user releases the given mouse button.
        /// </summary>
        public static bool GetMouseButtonUp(int button)
        {
            return GetMouseButtonUpNative(button);
        }

        /// <summary>
        /// The current mouse position in pixel coordinates.
        /// </summary>
        public static Vector2 mousePosition
        {
            get
            {
                GetMousePositionNative(out double x, out double y);
                return new Vector2((float)x, (float)y);
            }
        }

        /// <summary>
        /// The current mouse scroll delta.
        /// </summary>
        public static Vector2 mouseScrollDelta
        {
            get
            {
                GetMouseScrollDeltaNative(out double x, out double y);
                return new Vector2((float)x, (float)y);
            }
        }

        // ========== Gamepad Input ==========

        [DllImport(DllName, EntryPoint = "Input_GetGamepadButton")]
        private static extern bool GetGamepadButtonNative(int gamepadIndex, int button);

        [DllImport(DllName, EntryPoint = "Input_GetGamepadButtonDown")]
        private static extern bool GetGamepadButtonDownNative(int gamepadIndex, int button);

        [DllImport(DllName, EntryPoint = "Input_GetGamepadButtonUp")]
        private static extern bool GetGamepadButtonUpNative(int gamepadIndex, int button);

        [DllImport(DllName, EntryPoint = "Input_GetGamepadAxis")]
        private static extern double GetGamepadAxisNative(int gamepadIndex, int axis);

        [DllImport(DllName, EntryPoint = "Input_IsGamepadConnected")]
        private static extern bool IsGamepadConnectedNative(int gamepadIndex);

        /// <summary>
        /// Returns whether the given gamepad button is held down.
        /// </summary>
        public static bool GetGamepadButton(int gamepadIndex, GamepadButton button)
        {
            return GetGamepadButtonNative(gamepadIndex, (int)button);
        }

        /// <summary>
        /// Returns true during the frame the user pressed the given gamepad button.
        /// </summary>
        public static bool GetGamepadButtonDown(int gamepadIndex, GamepadButton button)
        {
            return GetGamepadButtonDownNative(gamepadIndex, (int)button);
        }

        /// <summary>
        /// Returns true during the frame the user releases the given gamepad button.
        /// </summary>
        public static bool GetGamepadButtonUp(int gamepadIndex, GamepadButton button)
        {
            return GetGamepadButtonUpNative(gamepadIndex, (int)button);
        }

        /// <summary>
        /// Returns the value of the given gamepad axis.
        /// </summary>
        public static float GetGamepadAxis(int gamepadIndex, GamepadAxis axis)
        {
            return (float)GetGamepadAxisNative(gamepadIndex, (int)axis);
        }

        /// <summary>
        /// Returns true if a gamepad is connected at the given index.
        /// </summary>
        public static bool IsGamepadConnected(int gamepadIndex)
        {
            return IsGamepadConnectedNative(gamepadIndex);
        }
    }

    /// <summary>
    /// Key codes (similar to Unity KeyCode)
    /// </summary>
    public enum KeyCode
    {
        None = 0,
        Space = 32,
        Enter = 13,
        Tab = 9,
        Backspace = 8,
        Delete = 127,
        Escape = 27,
        LeftShift = 340,
        RightShift = 344,
        LeftControl = 341,
        RightControl = 345,
        LeftAlt = 342,
        RightAlt = 346,
        LeftArrow = 262,
        RightArrow = 263,
        UpArrow = 264,
        DownArrow = 265,
        A = 65, B = 66, C = 67, D = 68, E = 69, F = 70, G = 71, H = 72,
        I = 73, J = 74, K = 75, L = 76, M = 77, N = 78, O = 79, P = 80,
        Q = 81, R = 82, S = 83, T = 84, U = 85, V = 86, W = 87, X = 88,
        Y = 89, Z = 90,
        Alpha0 = 48, Alpha1 = 49, Alpha2 = 50, Alpha3 = 51, Alpha4 = 52,
        Alpha5 = 53, Alpha6 = 54, Alpha7 = 55, Alpha8 = 56, Alpha9 = 57,
        Mouse0 = 0, Mouse1 = 1, Mouse2 = 2
    }

    /// <summary>
    /// Gamepad button codes
    /// </summary>
    public enum GamepadButton
    {
        A = 0,
        B = 1,
        X = 2,
        Y = 3,
        LeftBumper = 4,
        RightBumper = 5,
        Back = 6,
        Start = 7,
        LeftStick = 8,
        RightStick = 9,
        DPadUp = 10,
        DPadRight = 11,
        DPadDown = 12,
        DPadLeft = 13
    }

    /// <summary>
    /// Gamepad axis codes
    /// </summary>
    public enum GamepadAxis
    {
        LeftStickX = 0,
        LeftStickY = 1,
        RightStickX = 2,
        RightStickY = 3,
        LeftTrigger = 4,
        RightTrigger = 5
    }
}
