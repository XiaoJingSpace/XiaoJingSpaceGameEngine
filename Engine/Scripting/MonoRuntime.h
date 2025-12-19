#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

// Forward declarations for Mono API
struct _MonoDomain;
struct _MonoAssembly;
struct _MonoImage;
struct _MonoClass;
struct _MonoMethod;
struct _MonoObject;
struct _MonoException;

typedef struct _MonoDomain MonoDomain;
typedef struct _MonoAssembly MonoAssembly;
typedef struct _MonoImage MonoImage;
typedef struct _MonoClass MonoClass;
typedef struct _MonoMethod MonoMethod;
typedef struct _MonoObject MonoObject;
typedef struct _MonoException MonoException;

namespace Engine {
namespace Scripting {

/**
 * @brief Mono Runtime Integration
 * 
 * Provides Mono runtime integration for C# scripting support.
 * Falls back to .NET Hosting API if Mono is not available.
 */
class MonoRuntime {
public:
    /**
     * @brief Initialize Mono runtime
     * @param assemblyPath Path to the C# assembly (DLL)
     * @param configPath Path to runtimeconfig.json (optional)
     * @return true if successful
     */
    static bool Initialize(const std::string& assemblyPath, const std::string* configPath = nullptr);
    
    /**
     * @brief Shutdown Mono runtime
     */
    static void Shutdown();
    
    /**
     * @brief Check if runtime is initialized
     */
    static bool IsInitialized() { return s_initialized; }
    
    /**
     * @brief Load an assembly
     * @param assemblyPath Path to the assembly
     * @return true if successful
     */
    static bool LoadAssembly(const std::string& assemblyPath);
    
    /**
     * @brief Get a class from loaded assembly
     * @param namespaceName Namespace name
     * @param className Class name
     * @return MonoClass pointer, or nullptr if not found
     */
    static MonoClass* GetClass(const std::string& namespaceName, const std::string& className);
    
    /**
     * @brief Get a method from a class
     * @param klass Class to search
     * @param methodName Method name
     * @param paramCount Number of parameters (use -1 for any)
     * @return MonoMethod pointer, or nullptr if not found
     */
    static MonoMethod* GetMethod(MonoClass* klass, const std::string& methodName, int paramCount = -1);
    
    /**
     * @brief Call a static method
     * @param namespaceName Namespace of the class
     * @param className Name of the class
     * @param methodName Name of the method
     * @param args Arguments array (MonoObject* array)
     * @param exception Output exception pointer
     * @return Return value (MonoObject*), or nullptr for void methods
     */
    static MonoObject* CallStaticMethod(const std::string& namespaceName,
                                       const std::string& className,
                                       const std::string& methodName,
                                       void** args = nullptr,
                                       MonoException** exception = nullptr);
    
    /**
     * @brief Call a static method using cached method handle
     * @param method Method handle
     * @param args Arguments array
     * @param exception Output exception pointer
     * @return Return value (MonoObject*), or nullptr for void methods
     */
    static MonoObject* InvokeMethod(MonoMethod* method, void** args = nullptr, MonoException** exception = nullptr);
    
    /**
     * @brief Get method handle for caching
     * @param namespaceName Namespace of the class
     * @param className Name of the class
     * @param methodName Name of the method
     * @return MonoMethod pointer, or nullptr if not found
     */
    static MonoMethod* GetMethodHandle(const std::string& namespaceName,
                                      const std::string& className,
                                      const std::string& methodName);
    
    /**
     * @brief Convert C++ string to Mono string
     * @param str C++ string
     * @return MonoString object
     */
    static MonoObject* StringToMonoString(const std::string& str);
    
    /**
     * @brief Convert Mono string to C++ string
     * @param monoStr MonoString object
     * @return C++ string
     */
    static std::string MonoStringToString(MonoObject* monoStr);
    
    /**
     * @brief Check if Mono API is available
     */
    static bool IsMonoAvailable() { return s_monoAvailable; }
    
    /**
     * @brief Get last error message
     */
    static std::string GetLastError() { return s_lastError; }

private:
    static bool s_initialized;
    static bool s_monoAvailable;
    static std::string s_lastError;
    
    // Mono runtime data
    static MonoDomain* s_domain;
    static MonoAssembly* s_mainAssembly;
    static MonoImage* s_mainImage;
    
    // Loaded assemblies cache
    static std::vector<MonoAssembly*> s_loadedAssemblies;
    
    // Method cache
    static std::unordered_map<std::string, MonoMethod*> s_methodCache;
    
    // Mono API function pointers (loaded dynamically)
    struct MonoAPI {
        // Domain functions
        MonoDomain* (*mono_jit_init)(const char*);
        void (*mono_jit_cleanup)(MonoDomain*);
        MonoDomain* (*mono_domain_get)();
        
        // Assembly functions
        MonoAssembly* (*mono_domain_assembly_open)(MonoDomain*, const char*);
        MonoImage* (*mono_assembly_get_image)(MonoAssembly*);
        
        // Class functions
        MonoClass* (*mono_class_from_name)(MonoImage*, const char*, const char*);
        const char* (*mono_class_get_name)(MonoClass*);
        const char* (*mono_class_get_namespace)(MonoClass*);
        
        // Method functions
        MonoMethod* (*mono_class_get_method_from_name)(MonoClass*, const char*, int);
        const char* (*mono_method_get_name)(MonoMethod*);
        
        // Invocation functions
        MonoObject* (*mono_runtime_invoke)(MonoMethod*, void*, void**, MonoException**);
        
        // String functions
        MonoObject* (*mono_string_new_len)(MonoDomain*, const char*, unsigned int);
        char* (*mono_string_to_utf8)(MonoObject*);
        
        // Exception functions
        void (*mono_print_unhandled_exception)(MonoException*);
        const char* (*mono_exception_get_message)(MonoException*);
    };
    
    static MonoAPI s_monoAPI;
    
    // Load Mono library
    static bool LoadMonoLibrary();
    
    // Initialize Mono API function pointers
    static bool InitializeMonoAPI();
    
    // Free Mono library
    static void FreeMonoLibrary();
    
    // Library handle
    static void* s_monoLibrary;
    
    // Helper to get function pointer
    static void* GetMonoFunction(const char* name);
};

} // namespace Scripting
} // namespace Engine
