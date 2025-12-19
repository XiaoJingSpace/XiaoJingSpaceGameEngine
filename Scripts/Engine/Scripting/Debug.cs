using System;

namespace Engine
{
    /// <summary>
    /// Utility class for logging messages.
    /// Unity-compatible API.
    /// </summary>
    public static class Debug
    {
        /// <summary>
        /// Logs a message to the console.
        /// </summary>
        public static void Log(object message)
        {
            Console.WriteLine($"[LOG] {message}");
        }

        /// <summary>
        /// Logs a warning message to the console.
        /// </summary>
        public static void LogWarning(object message)
        {
            Console.WriteLine($"[WARNING] {message}");
        }

        /// <summary>
        /// Logs an error message to the console.
        /// </summary>
        public static void LogError(object message)
        {
            Console.Error.WriteLine($"[ERROR] {message}");
        }

        /// <summary>
        /// Logs an error message to the console with an exception.
        /// </summary>
        public static void LogError(object message, Exception exception)
        {
            Console.Error.WriteLine($"[ERROR] {message}");
            Console.Error.WriteLine($"Exception: {exception}");
        }

        /// <summary>
        /// Logs an exception to the console.
        /// </summary>
        public static void LogException(Exception exception)
        {
            Console.Error.WriteLine($"[EXCEPTION] {exception}");
        }
    }
}
