#pragma once

#include <string>
#include <functional>
#include <unordered_map>

namespace Engine {
namespace Scripting {

/**
 * @brief .NET Runtime Integration using P/Invoke
 * 
 * This implementation uses dynamic loading of C# DLL and P/Invoke
 * to call C# methods without requiring full Mono/.NET Hosting API integration.
 * 
 * The C# assembly must export C-style functions that can be called via P/Invoke.
 */
class DotNetRuntime {
public:
    // Function pointer types for C# exported functions
    using LifecycleFunction = void(*)();
    using TimeUpdateFunction = void(*)(float deltaTime, float realtimeSinceStartup);
    using IsDestroyedFunction = bool(*)(void* componentPtr);
    
    /**
     * @brief Initialize the runtime
     * @param assemblyPath Path to the C# DLL
     * @return true if successful
     */
    static bool Initialize(const std::string& assemblyPath);
    
    /**
     * @brief Shutdown the runtime
     */
    static void Shutdown();
    
    /**
     * @brief Check if runtime is initialized
     */
    static bool IsInitialized() { return s_initialized; }
    
    /**
     * @brief Get function pointer for a C# exported function
     */
    static void* GetFunction(const std::string& functionName);
    
    /**
     * @brief Call lifecycle method
     */
    static void CallLifecycleMethod(const std::string& methodName);
    
    /**
     * @brief Update time (calls C# Time.Update)
     */
    static void UpdateTime(float deltaTime, float realtimeSinceStartup);
    
    /**
     * @brief Check if MonoBehaviour is destroyed
     */
    static bool IsMonoBehaviourDestroyed(void* componentPtr);

private:
    static bool s_initialized;
    static void* s_libraryHandle; // DLL handle (HMODULE on Windows, void* on Linux)
    
    // Cached function pointers
    static std::unordered_map<std::string, void*> s_functionCache;
    
    // Load library dynamically
    static void* LoadLibrary(const std::string& path);
    
    // Get function address from library
    static void* GetProcAddress(void* handle, const std::string& name);
    
    // Free library
    static void FreeLibrary(void* handle);
};

} // namespace Scripting
} // namespace Engine
