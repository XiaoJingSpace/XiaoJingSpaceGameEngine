#include "DotNetHosting.h"
#include "../../Core/Log.h"
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <shlwapi.h>
#pragma comment(lib, "shlwapi.lib")
#else
#include <dlfcn.h>
#include <limits.h>
#endif

namespace Engine {
namespace Scripting {

bool DotNetHosting::s_initialized = false;
std::string DotNetHosting::s_assemblyPath;
void* DotNetHosting::s_hostfxrLibrary = nullptr;
load_assembly_and_get_function_pointer_fn DotNetHosting::s_loadAssemblyFn = nullptr;
std::unordered_map<std::string, void*> DotNetHosting::s_functionCache;
hostfxr_initialize_for_runtime_config_fn DotNetHosting::s_initFn = nullptr;
hostfxr_get_runtime_delegate_fn DotNetHosting::s_getDelegateFn = nullptr;
hostfxr_close_fn DotNetHosting::s_closeFn = nullptr;

#ifdef _WIN32
// Helper to get hostfxr path using nethost
extern "C" {
    int get_hostfxr_path(
        char_t* buffer,
        size_t* buffer_size,
        const struct get_hostfxr_parameters* parameters);
}

struct get_hostfxr_parameters {
    size_t size;
    const char_t* assembly_path;
    const char_t* dotnet_root;
};
#endif

bool DotNetHosting::LoadHostFxr() {
    if (s_hostfxrLibrary) {
        return true;
    }
    
#ifdef _WIN32
    // Try to find hostfxr.dll using nethost
    char_t buffer[MAX_PATH];
    size_t buffer_size = sizeof(buffer) / sizeof(char_t);
    
    // Try to get hostfxr path
    int rc = get_hostfxr_path(buffer, &buffer_size, nullptr);
    if (rc == 0) {
        std::string hostfxrPath = FromCharT(std::basic_string<char_t>(buffer, buffer_size));
        s_hostfxrLibrary = LoadLibrary(hostfxrPath);
        if (s_hostfxrLibrary) {
            Core::Log::InfoFmt("Loaded hostfxr from: %s", hostfxrPath.c_str());
        }
    }
    
    // Fallback: try common locations
    if (!s_hostfxrLibrary) {
        std::vector<std::string> searchPaths = {
            "C:/Program Files/dotnet/host/fxr/",
            "C:/Program Files (x86)/dotnet/host/fxr/",
        };
        
        // Try to find latest version
        for (const auto& basePath : searchPaths) {
            if (std::filesystem::exists(basePath)) {
                std::filesystem::path fxrPath(basePath);
                std::string latestVersion;
                double latestVersionNum = 0.0;
                
                for (const auto& entry : std::filesystem::directory_iterator(fxrPath)) {
                    if (entry.is_directory()) {
                        std::string version = entry.path().filename().string();
                        try {
                            double versionNum = std::stod(version);
                            if (versionNum > latestVersionNum) {
                                latestVersionNum = versionNum;
                                latestVersion = version;
                            }
                        } catch (...) {
                            // Ignore invalid version strings
                        }
                    }
                }
                
                if (!latestVersion.empty()) {
                    std::string hostfxrPath = basePath + latestVersion + "/hostfxr.dll";
                    if (std::filesystem::exists(hostfxrPath)) {
                        s_hostfxrLibrary = LoadLibrary(hostfxrPath);
                        if (s_hostfxrLibrary) {
                            Core::Log::InfoFmt("Loaded hostfxr from: %s", hostfxrPath.c_str());
                            break;
                        }
                    }
                }
            }
        }
    }
#else
    // Linux/macOS: try common locations
    std::vector<std::string> searchPaths = {
        "/usr/share/dotnet/host/fxr/",
        "/usr/local/share/dotnet/host/fxr/",
        "/opt/dotnet/host/fxr/",
    };
    
    for (const auto& basePath : searchPaths) {
        if (std::filesystem::exists(basePath)) {
            std::filesystem::path fxrPath(basePath);
            std::string latestVersion;
            double latestVersionNum = 0.0;
            
            for (const auto& entry : std::filesystem::directory_iterator(fxrPath)) {
                if (entry.is_directory()) {
                    std::string version = entry.path().filename().string();
                    try {
                        double versionNum = std::stod(version);
                        if (versionNum > latestVersionNum) {
                            latestVersionNum = versionNum;
                            latestVersion = version;
                        }
                    } catch (...) {
                        // Ignore invalid version strings
                    }
                }
            }
            
            if (!latestVersion.empty()) {
                std::string hostfxrPath = basePath + latestVersion + "/libhostfxr.so";
                #ifdef __APPLE__
                hostfxrPath = basePath + latestVersion + "/libhostfxr.dylib";
                #endif
                if (std::filesystem::exists(hostfxrPath)) {
                    s_hostfxrLibrary = LoadLibrary(hostfxrPath);
                    if (s_hostfxrLibrary) {
                        Core::Log::InfoFmt("Loaded hostfxr from: %s", hostfxrPath.c_str());
                        break;
                    }
                }
            }
        }
    }
#endif
    
    if (!s_hostfxrLibrary) {
        Core::Log::Error("Failed to load hostfxr library. .NET Hosting API not available.");
        return false;
    }
    
    // Get function pointers
    s_initFn = (hostfxr_initialize_for_runtime_config_fn)GetProcAddress(s_hostfxrLibrary, "hostfxr_initialize_for_runtime_config");
    s_getDelegateFn = (hostfxr_get_runtime_delegate_fn)GetProcAddress(s_hostfxrLibrary, "hostfxr_get_runtime_delegate");
    s_closeFn = (hostfxr_close_fn)GetProcAddress(s_hostfxrLibrary, "hostfxr_close");
    
    if (!s_initFn || !s_getDelegateFn || !s_closeFn) {
        Core::Log::Error("Failed to get hostfxr function pointers");
        FreeLibrary(s_hostfxrLibrary);
        s_hostfxrLibrary = nullptr;
        return false;
    }
    
    return true;
}

bool DotNetHosting::InitializeRuntime(const std::string* runtimeConfigPath) {
    if (!s_initFn || !s_getDelegateFn) {
        return false;
    }
    
    // Determine runtime config path
    std::string configPath;
    if (runtimeConfigPath && !runtimeConfigPath->empty()) {
        configPath = *runtimeConfigPath;
    } else {
        // Try to find runtimeconfig.json next to the assembly
        std::filesystem::path assemblyPath(s_assemblyPath);
        std::filesystem::path configPathObj = assemblyPath.parent_path() / (assemblyPath.stem().string() + ".runtimeconfig.json");
        if (std::filesystem::exists(configPathObj)) {
            configPath = configPathObj.string();
        } else {
            // Try default runtimeconfig.json
            configPathObj = assemblyPath.parent_path() / "runtimeconfig.json";
            if (std::filesystem::exists(configPathObj)) {
                configPath = configPathObj.string();
            }
        }
    }
    
    if (configPath.empty()) {
        Core::Log::Warning("No runtimeconfig.json found. Creating default configuration...");
        // Create a minimal runtimeconfig.json
        std::filesystem::path assemblyPath(s_assemblyPath);
        std::filesystem::path configPathObj = assemblyPath.parent_path() / (assemblyPath.stem().string() + ".runtimeconfig.json");
        std::ofstream configFile(configPathObj);
        if (configFile.is_open()) {
            configFile << "{\n";
            configFile << "  \"runtimeOptions\": {\n";
            configFile << "    \"tfm\": \"net6.0\",\n";
            configFile << "    \"rollForward\": \"LatestMinor\"\n";
            configFile << "  }\n";
            configFile << "}\n";
            configFile.close();
            configPath = configPathObj.string();
            Core::Log::InfoFmt("Created default runtimeconfig.json: %s", configPath.c_str());
        }
    }
    
    if (configPath.empty()) {
        Core::Log::Error("Cannot initialize .NET runtime without runtimeconfig.json");
        return false;
    }
    
    // Initialize runtime
    std::basic_string<char_t> configPathWide = ToCharT(configPath);
    hostfxr_handle cxt = nullptr;
    int rc = s_initFn(configPathWide.c_str(), nullptr, &cxt);
    if (rc != 0 || cxt == nullptr) {
        Core::Log::ErrorFmt("Failed to initialize .NET runtime: 0x%x", rc);
        return false;
    }
    
    // Get load_assembly_and_get_function_pointer delegate
    void* loadAssemblyPtr = nullptr;
    rc = s_getDelegateFn(cxt, hdt_load_assembly_and_get_function_pointer, &loadAssemblyPtr);
    if (rc != 0 || loadAssemblyPtr == nullptr) {
        Core::Log::ErrorFmt("Failed to get load_assembly_and_get_function_pointer delegate: 0x%x", rc);
        s_closeFn(cxt);
        return false;
    }
    
    s_loadAssemblyFn = (load_assembly_and_get_function_pointer_fn)loadAssemblyPtr;
    
    // Close context (delegate is valid after closing)
    s_closeFn(cxt);
    
    Core::Log::Info(".NET runtime initialized successfully");
    return true;
}

bool DotNetHosting::Initialize(const std::string& assemblyPath, const std::string* runtimeConfigPath) {
    if (s_initialized) {
        return true;
    }
    
    if (!std::filesystem::exists(assemblyPath)) {
        Core::Log::ErrorFmt("C# assembly not found: %s", assemblyPath.c_str());
        return false;
    }
    
    s_assemblyPath = assemblyPath;
    
    // Load hostfxr library
    if (!LoadHostFxr()) {
        Core::Log::Warning("Failed to load hostfxr. C# scripting will not be available.");
        Core::Log::Warning("Please ensure .NET SDK is installed and hostfxr is available.");
        return false;
    }
    
    // Initialize runtime
    if (!InitializeRuntime(runtimeConfigPath)) {
        Core::Log::Error("Failed to initialize .NET runtime");
        return false;
    }
    
    s_initialized = true;
    Core::Log::InfoFmt("C# scripting runtime initialized: %s", assemblyPath.c_str());
    return true;
}

void DotNetHosting::Shutdown() {
    if (!s_initialized) {
        return;
    }
    
    // Clear function cache
    s_functionCache.clear();
    
    // Free hostfxr library
    if (s_hostfxrLibrary) {
        FreeLibrary(s_hostfxrLibrary);
        s_hostfxrLibrary = nullptr;
    }
    
    s_loadAssemblyFn = nullptr;
    s_initFn = nullptr;
    s_getDelegateFn = nullptr;
    s_closeFn = nullptr;
    
    s_initialized = false;
    Core::Log::Info(".NET hosting runtime shut down");
}

void* DotNetHosting::GetFunction(const std::string& typeName, const std::string& methodName) {
    if (!s_initialized || !s_loadAssemblyFn) {
        return nullptr;
    }
    
    // Check cache first
    std::string cacheKey = typeName + "::" + methodName;
    auto it = s_functionCache.find(cacheKey);
    if (it != s_functionCache.end()) {
        return it->second;
    }
    
    // Load assembly and get function pointer
    std::basic_string<char_t> assemblyPathWide = ToCharT(s_assemblyPath);
    std::basic_string<char_t> typeNameWide = ToCharT(typeName);
    std::basic_string<char_t> methodNameWide = ToCharT(methodName);
    
    void* functionPtr = nullptr;
    int rc = s_loadAssemblyFn(
        assemblyPathWide.c_str(),
        typeNameWide.c_str(),
        methodNameWide.c_str(),
        nullptr, // delegate_type_name (nullptr = use default signature)
        nullptr, // reserved
        &functionPtr
    );
    
    if (rc == 0 && functionPtr) {
        s_functionCache[cacheKey] = functionPtr;
        Core::Log::InfoFmt("Loaded function: %s::%s", typeName.c_str(), methodName.c_str());
    } else {
        Core::Log::WarningFmt("Failed to load function %s::%s: 0x%x", typeName.c_str(), methodName.c_str(), rc);
    }
    
    return functionPtr;
}

void DotNetHosting::CallLifecycleMethod(const std::string& methodName) {
    void* func = GetFunction("Engine.ScriptingExports", methodName);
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

void DotNetHosting::UpdateTime(float deltaTime, float realtimeSinceStartup) {
    void* func = GetFunction("Engine.ScriptingExports", "TimeUpdate");
    if (func) {
        TimeUpdateFunction timeFunc = reinterpret_cast<TimeUpdateFunction>(func);
        try {
            timeFunc(deltaTime, realtimeSinceStartup);
        } catch (...) {
            Core::Log::Error("Exception calling TimeUpdate");
        }
    }
}

bool DotNetHosting::IsMonoBehaviourDestroyed(void* componentPtr) {
    void* func = GetFunction("Engine.ScriptingExports", "MonoBehaviour_IsDestroyed");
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

void DotNetHosting::DispatchPhysicsEvent(void* gameObject, void* collision, bool isTrigger, int eventType) {
    if (!s_initialized || !s_loadAssemblyFn) {
        return;
    }
    
    // Get function pointer for physics event dispatcher
    std::string methodName;
    switch (eventType) {
        case 0: methodName = isTrigger ? "OnTriggerEnter" : "OnCollisionEnter"; break;
        case 1: methodName = isTrigger ? "OnTriggerStay" : "OnCollisionStay"; break;
        case 2: methodName = isTrigger ? "OnTriggerExit" : "OnCollisionExit"; break;
        default: return;
    }
    
    // Check cache first
    std::string cacheKey = "Engine.PhysicsEventDispatcher::" + methodName;
    auto it = s_functionCache.find(cacheKey);
    void* func = nullptr;
    
    if (it != s_functionCache.end()) {
        func = it->second;
    } else {
        // Load function from assembly
        std::basic_string<char_t> assemblyPathWide = ToCharT(s_assemblyPath);
        std::basic_string<char_t> typeNameWide = ToCharT("Engine.PhysicsEventDispatcher");
        std::basic_string<char_t> methodNameWide = ToCharT(methodName);
        
        int rc = s_loadAssemblyFn(
            assemblyPathWide.c_str(),
            typeNameWide.c_str(),
            methodNameWide.c_str(),
            nullptr, // delegate_type_name
            nullptr, // reserved
            &func
        );
        
        if (rc == 0 && func) {
            s_functionCache[cacheKey] = func;
        } else {
            Core::Log::WarningFmt("Failed to load physics event function %s::%s: 0x%x", 
                                 "Engine.PhysicsEventDispatcher", methodName.c_str(), rc);
            return;
        }
    }
    
    if (func) {
        // Function signature: void Dispatch(IntPtr gameObject, IntPtr collision)
        // Note: C# PhysicsEventDispatcher methods take (IntPtr, IntPtr), not (void*, void*, bool)
        // The isTrigger flag is determined by which method is called
        using PhysicsEventFunction = void(*)(void*, void*);
        PhysicsEventFunction eventFunc = reinterpret_cast<PhysicsEventFunction>(func);
        try {
            eventFunc(gameObject, collision);
        } catch (...) {
            Core::Log::ErrorFmt("Exception calling physics event: %s", methodName.c_str());
        }
    }
}

void* DotNetHosting::LoadLibrary(const std::string& path) {
#ifdef _WIN32
    return LoadLibraryA(path.c_str());
#else
    return dlopen(path.c_str(), RTLD_LAZY);
#endif
}

void* DotNetHosting::GetProcAddress(void* handle, const std::string& name) {
    if (!handle) {
        return nullptr;
    }
    
#ifdef _WIN32
    return GetProcAddress(static_cast<HMODULE>(handle), name.c_str());
#else
    return dlsym(handle, name.c_str());
#endif
}

void DotNetHosting::FreeLibrary(void* handle) {
    if (!handle) {
        return;
    }
    
#ifdef _WIN32
    FreeLibrary(static_cast<HMODULE>(handle));
#else
    dlclose(handle);
#endif
}

std::basic_string<char_t> DotNetHosting::ToCharT(const std::string& str) {
#ifdef _WIN32
    // Convert UTF-8 to UTF-16
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    if (size <= 0) {
        return std::basic_string<char_t>();
    }
    std::vector<wchar_t> buffer(size);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, buffer.data(), size);
    return std::basic_string<char_t>(buffer.data());
#else
    return std::basic_string<char_t>(str.begin(), str.end());
#endif
}

std::string DotNetHosting::FromCharT(const std::basic_string<char_t>& str) {
#ifdef _WIN32
    // Convert UTF-16 to UTF-8
    int size = WideCharToMultiByte(CP_UTF8, 0, str.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size <= 0) {
        return std::string();
    }
    std::vector<char> buffer(size);
    WideCharToMultiByte(CP_UTF8, 0, str.c_str(), -1, buffer.data(), size, nullptr, nullptr);
    return std::string(buffer.data());
#else
    return std::string(str.begin(), str.end());
#endif
}

} // namespace Scripting
} // namespace Engine
