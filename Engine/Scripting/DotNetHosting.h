#pragma once

#include <string>
#include <functional>
#include <unordered_map>

// Forward declarations for .NET Hosting API types
// These match the types from hostfxr.h and coreclr_delegates.h
typedef void* hostfxr_handle;
typedef int32_t (*hostfxr_initialize_for_runtime_config_fn)(
    const char_t* runtime_config_path,
    const hostfxr_initialize_parameters* parameters,
    hostfxr_handle* host_context_handle);
typedef int32_t (*hostfxr_get_runtime_delegate_fn)(
    hostfxr_handle host_context_handle,
    int32_t type,
    void** delegate);
typedef int32_t (*hostfxr_close_fn)(hostfxr_handle host_context_handle);

typedef int32_t (*load_assembly_and_get_function_pointer_fn)(
    const char_t* assembly_path,
    const char_t* type_name,
    const char_t* method_name,
    const char_t* delegate_type_name,
    void* reserved,
    void** delegate);

#ifdef _WIN32
typedef wchar_t char_t;
#else
typedef char char_t;
#endif

struct hostfxr_initialize_parameters {
    size_t size;
    const char_t* host_path;
    const char_t* dotnet_root;
};

enum hostfxr_delegate_type {
    hdt_load_assembly_and_get_function_pointer = 1
};

namespace Engine {
namespace Scripting {

/**
 * @brief .NET Hosting API Integration
 * 
 * Uses .NET Hosting API (hostfxr) to load C# assemblies and get function pointers.
 * This is the proper way to host .NET runtime in a native application.
 */
class DotNetHosting {
public:
    // Function pointer types for C# exported functions
    using LifecycleFunction = void(*)();
    using TimeUpdateFunction = void(*)(float deltaTime, float realtimeSinceStartup);
    using IsDestroyedFunction = bool(*)(void* componentPtr);
    using PhysicsEventFunction = void(*)(void* gameObject, void* collision, bool isTrigger);
    
    /**
     * @brief Initialize the .NET hosting runtime
     * @param assemblyPath Path to the C# DLL
     * @param runtimeConfigPath Path to runtimeconfig.json (optional, can be nullptr)
     * @return true if successful
     */
    static bool Initialize(const std::string& assemblyPath, const std::string* runtimeConfigPath = nullptr);
    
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
     * @param typeName Fully qualified type name (e.g., "Engine.ScriptingExports")
     * @param methodName Method name (e.g., "InitializeComponents")
     * @return Function pointer, or nullptr if not found
     */
    static void* GetFunction(const std::string& typeName, const std::string& methodName);
    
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
    
    /**
     * @brief Dispatch physics event to C# scripts
     * @param gameObject GameObject pointer
     * @param collision Collision data pointer (or collider for triggers)
     * @param isTrigger Whether this is a trigger event
     * @param eventType Event type: 0=Enter, 1=Stay, 2=Exit
     */
    static void DispatchPhysicsEvent(void* gameObject, void* collision, bool isTrigger, int eventType);

private:
    static bool s_initialized;
    static std::string s_assemblyPath;
    static void* s_hostfxrLibrary; // hostfxr.dll handle
    static load_assembly_and_get_function_pointer_fn s_loadAssemblyFn;
    
    // Cached function pointers
    static std::unordered_map<std::string, void*> s_functionCache;
    
    // Hosting API function pointers
    static hostfxr_initialize_for_runtime_config_fn s_initFn;
    static hostfxr_get_runtime_delegate_fn s_getDelegateFn;
    static hostfxr_close_fn s_closeFn;
    
    // Load hostfxr library
    static bool LoadHostFxr();
    
    // Initialize .NET runtime
    static bool InitializeRuntime(const std::string* runtimeConfigPath);
    
    // Load library dynamically
    static void* LoadLibrary(const std::string& path);
    
    // Get function address from library
    static void* GetProcAddress(void* handle, const std::string& name);
    
    // Free library
    static void FreeLibrary(void* handle);
    
    // Convert string to char_t*
    static std::basic_string<char_t> ToCharT(const std::string& str);
    static std::string FromCharT(const std::basic_string<char_t>& str);
};

} // namespace Scripting
} // namespace Engine
