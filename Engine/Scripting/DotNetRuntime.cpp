#include "DotNetRuntime.h"
#include "DotNetHosting.h"
#include "../../Core/Log.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace Engine {
namespace Scripting {

bool DotNetRuntime::s_initialized = false;
void* DotNetRuntime::s_libraryHandle = nullptr;
std::unordered_map<std::string, void*> DotNetRuntime::s_functionCache;

bool DotNetRuntime::Initialize(const std::string& assemblyPath) {
    if (s_initialized) {
        return true;
    }
    
    // Try using .NET Hosting API first
    if (DotNetHosting::Initialize(assemblyPath)) {
        s_initialized = true;
        Core::Log::Info("Using .NET Hosting API for C# runtime");
        return true;
    }
    
    // Fallback: Try direct DLL loading (won't work for .NET DLLs, but keep for compatibility)
    Core::Log::Warning("Failed to initialize .NET Hosting API. C# scripting may not work.");
    Core::Log::Warning("Please ensure .NET SDK is installed.");
    
    s_initialized = false;
    return false;
}

void DotNetRuntime::Shutdown() {
    if (!s_initialized) {
        return;
    }
    
    // Shutdown .NET Hosting API
    DotNetHosting::Shutdown();
    
    // Clear function cache
    s_functionCache.clear();
    
    // Free library (if using fallback)
    if (s_libraryHandle) {
        FreeLibrary(s_libraryHandle);
        s_libraryHandle = nullptr;
    }
    
    s_initialized = false;
}

void* DotNetRuntime::GetFunction(const std::string& functionName) {
    if (!s_initialized) {
        return nullptr;
    }
    
    // Use .NET Hosting API if available
    if (DotNetHosting::IsInitialized()) {
        // Map function names to type::method format
        // For lifecycle methods: "Engine_LifecycleScheduler_InitializeComponents" -> "Engine.ScriptingExports", "InitializeComponents"
        std::string typeName = "Engine.ScriptingExports";
        std::string methodName = functionName;
        
        // Handle special cases
        if (functionName == "Time_Update") {
            methodName = "TimeUpdate";
        } else if (functionName.find("Engine_LifecycleScheduler_") == 0) {
            methodName = functionName.substr(28); // Remove "Engine_LifecycleScheduler_" prefix
        }
        
        return DotNetHosting::GetFunction(typeName, methodName);
    }
    
    // Fallback: direct DLL loading (won't work for .NET DLLs)
    if (!s_libraryHandle) {
        return nullptr;
    }
    
    // Check cache first
    auto it = s_functionCache.find(functionName);
    if (it != s_functionCache.end()) {
        return it->second;
    }
    
    // Get function address
    void* func = GetProcAddress(s_libraryHandle, functionName);
    if (func) {
        s_functionCache[functionName] = func;
    }
    
    return func;
}

void DotNetRuntime::CallLifecycleMethod(const std::string& methodName) {
    // Use .NET Hosting API if available
    if (DotNetHosting::IsInitialized()) {
        DotNetHosting::CallLifecycleMethod(methodName);
        return;
    }
    
    // Fallback
    void* func = GetFunction(methodName);
    if (func) {
        LifecycleFunction lifecycleFunc = reinterpret_cast<LifecycleFunction>(func);
        try {
            lifecycleFunc();
        } catch (...) {
            Core::Log::ErrorFmt("Exception calling lifecycle method: %s", methodName.c_str());
        }
    } else {
        Core::Log::WarningFmt("Lifecycle method not found: %s", methodName.c_str());
    }
}

void DotNetRuntime::UpdateTime(float deltaTime, float realtimeSinceStartup) {
    // Use .NET Hosting API if available
    if (DotNetHosting::IsInitialized()) {
        DotNetHosting::UpdateTime(deltaTime, realtimeSinceStartup);
        return;
    }
    
    // Fallback
    void* func = GetFunction("Time_Update");
    if (func) {
        TimeUpdateFunction timeFunc = reinterpret_cast<TimeUpdateFunction>(func);
        try {
            timeFunc(deltaTime, realtimeSinceStartup);
        } catch (...) {
            Core::Log::Error("Exception calling Time_Update");
        }
    }
}

bool DotNetRuntime::IsMonoBehaviourDestroyed(void* componentPtr) {
    // Use .NET Hosting API if available
    if (DotNetHosting::IsInitialized()) {
        return DotNetHosting::IsMonoBehaviourDestroyed(componentPtr);
    }
    
    // Fallback
    void* func = GetFunction("MonoBehaviour_IsDestroyed");
    if (func) {
        IsDestroyedFunction isDestroyedFunc = reinterpret_cast<IsDestroyedFunction>(func);
        try {
            return isDestroyedFunc(componentPtr);
        } catch (...) {
            Core::Log::Error("Exception calling MonoBehaviour_IsDestroyed");
            return false;
        }
    }
    return false;
}

void* DotNetRuntime::LoadLibrary(const std::string& path) {
#ifdef _WIN32
    return LoadLibraryA(path.c_str());
#else
    return dlopen(path.c_str(), RTLD_LAZY);
#endif
}

void* DotNetRuntime::GetProcAddress(void* handle, const std::string& name) {
    if (!handle) {
        return nullptr;
    }
    
#ifdef _WIN32
    return GetProcAddress(static_cast<HMODULE>(handle), name.c_str());
#else
    return dlsym(handle, name.c_str());
#endif
}

void DotNetRuntime::FreeLibrary(void* handle) {
    if (!handle) {
        return;
    }
    
#ifdef _WIN32
    FreeLibrary(static_cast<HMODULE>(handle));
#else
    dlclose(handle);
#endif
}

} // namespace Scripting
} // namespace Engine
