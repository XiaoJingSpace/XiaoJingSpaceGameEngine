#include "MonoRuntime.h"
#include "DotNetHosting.h"
#include "../../Core/Log.h"
#include <filesystem>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace Engine {
namespace Scripting {

// Static member initialization
bool MonoRuntime::s_initialized = false;
bool MonoRuntime::s_monoAvailable = false;
std::string MonoRuntime::s_lastError;
MonoDomain* MonoRuntime::s_domain = nullptr;
MonoAssembly* MonoRuntime::s_mainAssembly = nullptr;
MonoImage* MonoRuntime::s_mainImage = nullptr;
std::vector<MonoAssembly*> MonoRuntime::s_loadedAssemblies;
std::unordered_map<std::string, MonoMethod*> MonoRuntime::s_methodCache;
MonoRuntime::MonoAPI MonoRuntime::s_monoAPI = {};
void* MonoRuntime::s_monoLibrary = nullptr;

void* MonoRuntime::GetMonoFunction(const char* name) {
    if (!s_monoLibrary) {
        return nullptr;
    }
    
#ifdef _WIN32
    return GetProcAddress(static_cast<HMODULE>(s_monoLibrary), name);
#else
    return dlsym(s_monoLibrary, name);
#endif
}

bool MonoRuntime::LoadMonoLibrary() {
    if (s_monoLibrary) {
        return true;
    }
    
    // Try to find Mono library
    std::vector<std::string> searchPaths;
    
#ifdef _WIN32
    searchPaths = {
        "mono-2.0-sgen.dll",
        "mono-2.0.dll",
        "C:/Program Files/Mono/bin/mono-2.0-sgen.dll",
        "C:/Program Files (x86)/Mono/bin/mono-2.0-sgen.dll",
    };
#elif __APPLE__
    searchPaths = {
        "libmonosgen-2.0.dylib",
        "/Library/Frameworks/Mono.framework/Versions/Current/lib/libmonosgen-2.0.dylib",
        "/usr/local/lib/libmonosgen-2.0.dylib",
    };
#else
    searchPaths = {
        "libmonosgen-2.0.so",
        "libmonosgen-2.0.so.1",
        "/usr/lib/libmonosgen-2.0.so",
        "/usr/local/lib/libmonosgen-2.0.so",
    };
#endif
    
    for (const auto& path : searchPaths) {
#ifdef _WIN32
        s_monoLibrary = LoadLibraryA(path.c_str());
#else
        s_monoLibrary = dlopen(path.c_str(), RTLD_LAZY);
#endif
        
        if (s_monoLibrary) {
            Core::Log::InfoFmt("Loaded Mono library from: %s", path.c_str());
            return true;
        }
    }
    
    Core::Log::Warning("Mono library not found. Will use .NET Hosting API fallback.");
    return false;
}

bool MonoRuntime::InitializeMonoAPI() {
    if (!s_monoLibrary) {
        return false;
    }
    
    // Load all required Mono API functions
    s_monoAPI.mono_jit_init = (MonoDomain*(*)(const char*))GetMonoFunction("mono_jit_init");
    s_monoAPI.mono_jit_cleanup = (void(*)(MonoDomain*))GetMonoFunction("mono_jit_cleanup");
    s_monoAPI.mono_domain_get = (MonoDomain*(*)())GetMonoFunction("mono_domain_get");
    s_monoAPI.mono_domain_assembly_open = (MonoAssembly*(*)(MonoDomain*, const char*))GetMonoFunction("mono_domain_assembly_open");
    s_monoAPI.mono_assembly_get_image = (MonoImage*(*)(MonoAssembly*))GetMonoFunction("mono_assembly_get_image");
    s_monoAPI.mono_class_from_name = (MonoClass*(*)(MonoImage*, const char*, const char*))GetMonoFunction("mono_class_from_name");
    s_monoAPI.mono_class_get_name = (const char*(*)(MonoClass*))GetMonoFunction("mono_class_get_name");
    s_monoAPI.mono_class_get_namespace = (const char*(*)(MonoClass*))GetMonoFunction("mono_class_get_namespace");
    s_monoAPI.mono_class_get_method_from_name = (MonoMethod*(*)(MonoClass*, const char*, int))GetMonoFunction("mono_class_get_method_from_name");
    s_monoAPI.mono_method_get_name = (const char*(*)(MonoMethod*))GetMonoFunction("mono_method_get_name");
    s_monoAPI.mono_runtime_invoke = (MonoObject*(*)(MonoMethod*, void*, void**, MonoException**))GetMonoFunction("mono_runtime_invoke");
    s_monoAPI.mono_string_new_len = (MonoObject*(*)(MonoDomain*, const char*, unsigned int))GetMonoFunction("mono_string_new_len");
    s_monoAPI.mono_string_to_utf8 = (char*(*)(MonoObject*))GetMonoFunction("mono_string_to_utf8");
    s_monoAPI.mono_print_unhandled_exception = (void(*)(MonoException*))GetMonoFunction("mono_print_unhandled_exception");
    s_monoAPI.mono_exception_get_message = (const char*(*)(MonoException*))GetMonoFunction("mono_exception_get_message");
    
    // Check if all critical functions are loaded
    if (!s_monoAPI.mono_jit_init || !s_monoAPI.mono_domain_assembly_open || 
        !s_monoAPI.mono_class_from_name || !s_monoAPI.mono_runtime_invoke) {
        Core::Log::Error("Failed to load required Mono API functions");
        return false;
    }
    
    return true;
}

void MonoRuntime::FreeMonoLibrary() {
    if (s_monoLibrary) {
#ifdef _WIN32
        FreeLibrary(static_cast<HMODULE>(s_monoLibrary));
#else
        dlclose(s_monoLibrary);
#endif
        s_monoLibrary = nullptr;
    }
    
    // Clear API function pointers
    s_monoAPI = {};
}

bool MonoRuntime::Initialize(const std::string& assemblyPath, const std::string* configPath) {
    if (s_initialized) {
        return true;
    }
    
    if (!std::filesystem::exists(assemblyPath)) {
        s_lastError = "Assembly file not found: " + assemblyPath;
        Core::Log::Error(s_lastError.c_str());
        return false;
    }
    
    // Try to load Mono library first
    if (LoadMonoLibrary() && InitializeMonoAPI()) {
        s_monoAvailable = true;
        
        // Initialize Mono runtime
        s_domain = s_monoAPI.mono_jit_init("EngineDomain");
        if (!s_domain) {
            s_lastError = "Failed to initialize Mono domain";
            Core::Log::Error(s_lastError.c_str());
            FreeMonoLibrary();
            s_monoAvailable = false;
        } else {
            Core::Log::Info("Mono runtime initialized successfully");
            
            // Load main assembly
            if (LoadAssembly(assemblyPath)) {
                s_initialized = true;
                return true;
            } else {
                s_monoAPI.mono_jit_cleanup(s_domain);
                s_domain = nullptr;
                FreeMonoLibrary();
                s_monoAvailable = false;
            }
        }
    }
    
    // Fallback to .NET Hosting API
    Core::Log::Info("Falling back to .NET Hosting API");
    if (DotNetHosting::Initialize(assemblyPath, configPath)) {
        s_initialized = true;
        s_monoAvailable = false;
        Core::Log::Info("Using .NET Hosting API for C# scripting");
        return true;
    }
    
    s_lastError = "Failed to initialize both Mono and .NET runtime";
    Core::Log::Error(s_lastError.c_str());
    return false;
}

void MonoRuntime::Shutdown() {
    if (!s_initialized) {
        return;
    }
    
    if (s_monoAvailable && s_domain) {
        // Clear caches
        s_methodCache.clear();
        s_loadedAssemblies.clear();
        
        // Cleanup Mono
        if (s_monoAPI.mono_jit_cleanup) {
            s_monoAPI.mono_jit_cleanup(s_domain);
        }
        s_domain = nullptr;
        s_mainAssembly = nullptr;
        s_mainImage = nullptr;
        
        FreeMonoLibrary();
    } else {
        // Shutdown .NET Hosting API
        DotNetHosting::Shutdown();
    }
    
    s_initialized = false;
    s_monoAvailable = false;
    Core::Log::Info("Scripting runtime shut down");
}

bool MonoRuntime::LoadAssembly(const std::string& assemblyPath) {
    if (!s_monoAvailable || !s_domain) {
        // Fallback: assembly loading is handled by DotNetHosting
        return true;
    }
    
    if (!std::filesystem::exists(assemblyPath)) {
        s_lastError = "Assembly file not found: " + assemblyPath;
        return false;
    }
    
    std::string absPath = std::filesystem::absolute(assemblyPath).string();
    s_mainAssembly = s_monoAPI.mono_domain_assembly_open(s_domain, absPath.c_str());
    
    if (!s_mainAssembly) {
        s_lastError = "Failed to load assembly: " + assemblyPath;
        Core::Log::Error(s_lastError.c_str());
        return false;
    }
    
    s_mainImage = s_monoAPI.mono_assembly_get_image(s_mainAssembly);
    if (!s_mainImage) {
        s_lastError = "Failed to get assembly image";
        return false;
    }
    
    s_loadedAssemblies.push_back(s_mainAssembly);
    Core::Log::InfoFmt("Loaded assembly: %s", assemblyPath.c_str());
    return true;
}

MonoClass* MonoRuntime::GetClass(const std::string& namespaceName, const std::string& className) {
    if (!s_monoAvailable || !s_mainImage) {
        return nullptr;
    }
    
    return s_monoAPI.mono_class_from_name(s_mainImage, namespaceName.c_str(), className.c_str());
}

MonoMethod* MonoRuntime::GetMethod(MonoClass* klass, const std::string& methodName, int paramCount) {
    if (!s_monoAvailable || !klass) {
        return nullptr;
    }
    
    return s_monoAPI.mono_class_get_method_from_name(klass, methodName.c_str(), paramCount);
}

MonoMethod* MonoRuntime::GetMethodHandle(const std::string& namespaceName,
                                        const std::string& className,
                                        const std::string& methodName) {
    if (!s_initialized) {
        return nullptr;
    }
    
    // Check cache
    std::string cacheKey = namespaceName + "::" + className + "::" + methodName;
    auto it = s_methodCache.find(cacheKey);
    if (it != s_methodCache.end()) {
        return it->second;
    }
    
    if (s_monoAvailable) {
        MonoClass* klass = GetClass(namespaceName, className);
        if (klass) {
            MonoMethod* method = GetMethod(klass, methodName);
            if (method) {
                s_methodCache[cacheKey] = method;
                return method;
            }
        }
    }
    
    return nullptr;
}

MonoObject* MonoRuntime::CallStaticMethod(const std::string& namespaceName,
                                         const std::string& className,
                                         const std::string& methodName,
                                         void** args,
                                         MonoException** exception) {
    if (!s_initialized) {
        return nullptr;
    }
    
    if (s_monoAvailable) {
        MonoMethod* method = GetMethodHandle(namespaceName, className, methodName);
        if (method) {
            return InvokeMethod(method, args, exception);
        }
    } else {
        // Fallback to DotNetHosting
        DotNetHosting::CallLifecycleMethod(methodName);
    }
    
    return nullptr;
}

MonoObject* MonoRuntime::InvokeMethod(MonoMethod* method, void** args, MonoException** exception) {
    if (!s_monoAvailable || !method || !s_domain) {
        return nullptr;
    }
    
    MonoException* exc = nullptr;
    MonoObject* result = s_monoAPI.mono_runtime_invoke(method, nullptr, args, &exc);
    
    if (exc) {
        if (exception) {
            *exception = exc;
        }
        
        if (s_monoAPI.mono_print_unhandled_exception) {
            s_monoAPI.mono_print_unhandled_exception(exc);
        }
        
        const char* msg = s_monoAPI.mono_exception_get_message ? s_monoAPI.mono_exception_get_message(exc) : "Unknown exception";
        Core::Log::ErrorFmt("Exception in C# method: %s", msg);
    }
    
    return result;
}

MonoObject* MonoRuntime::StringToMonoString(const std::string& str) {
    if (!s_monoAvailable || !s_domain || !s_monoAPI.mono_string_new_len) {
        return nullptr;
    }
    
    return s_monoAPI.mono_string_new_len(s_domain, str.c_str(), static_cast<unsigned int>(str.length()));
}

std::string MonoRuntime::MonoStringToString(MonoObject* monoStr) {
    if (!s_monoAvailable || !monoStr || !s_monoAPI.mono_string_to_utf8) {
        return "";
    }
    
    char* utf8 = s_monoAPI.mono_string_to_utf8(monoStr);
    if (!utf8) {
        return "";
    }
    
    std::string result(utf8);
    // Note: mono_string_to_utf8 returns allocated memory that should be freed
    // but Mono API doesn't provide a free function, so we rely on GC
    return result;
}

} // namespace Scripting
} // namespace Engine
