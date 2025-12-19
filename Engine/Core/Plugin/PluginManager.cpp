// CRITICAL: Include standard library headers BEFORE Engine namespace
#include <filesystem>
#include <algorithm>

#ifdef _WIN32
    #include <windows.h>
    #define PLUGIN_EXTENSION ".dll"
    #define PLUGIN_LOAD(path) LoadLibraryA(path.c_str())
    #define PLUGIN_UNLOAD(handle) FreeLibrary((HMODULE)handle)
    #define PLUGIN_SYMBOL(handle, name) GetProcAddress((HMODULE)handle, name)
#else
    #include <dlfcn.h>
    #ifdef __APPLE__
        #define PLUGIN_EXTENSION ".dylib"
    #else
        #define PLUGIN_EXTENSION ".so"
    #endif
    #define PLUGIN_LOAD(path) dlopen(path.c_str(), RTLD_LAZY)
    #define PLUGIN_UNLOAD(handle) dlclose(handle)
    #define PLUGIN_SYMBOL(handle, name) dlsym(handle, name)
#endif

// Include Engine headers AFTER standard library
#include "PluginManager.h"
#include "../../Core/Log.h"

namespace Engine::Core::Plugin {

// Plugin entry point function types
using PluginCreateFunc = IPlugin*(*)();
using PluginDestroyFunc = void(*)(IPlugin*);
using PluginGetInfoFunc = PluginInfo(*)();

PluginManager& PluginManager::GetInstance() {
    static PluginManager instance;
    return instance;
}

PluginManager::~PluginManager() {
    ShutdownAll();
}

std::shared_ptr<PluginHandle> PluginManager::LoadPlugin(const std::string& path) {
    namespace fs = ::std::filesystem;
    
    // Check if already loaded
    fs::path filePath(path);
    std::string pluginName = filePath.stem().string();
    
    auto it = m_plugins.find(pluginName);
    if (it != m_plugins.end()) {
        Core::Log::WarningFmt("Plugin %s is already loaded", pluginName.c_str());
        return it->second;
    }
    
    // Check if file exists
    if (!fs::exists(path)) {
        Core::Log::ErrorFmt("Plugin file not found: %s", path.c_str());
        return nullptr;
    }
    
    // Load library
    void* libraryHandle = PLUGIN_LOAD(path);
    if (!libraryHandle) {
#ifdef _WIN32
        DWORD error = GetLastError();
        Core::Log::ErrorFmt("Failed to load plugin %s: Error code %lu", path.c_str(), error);
#else
        const char* error = dlerror();
        Core::Log::ErrorFmt("Failed to load plugin %s: %s", path.c_str(), error ? error : "Unknown error");
#endif
        return nullptr;
    }
    
    // Get plugin functions
    PluginCreateFunc createFunc = (PluginCreateFunc)PLUGIN_SYMBOL(libraryHandle, "CreatePlugin");
    PluginDestroyFunc destroyFunc = (PluginDestroyFunc)PLUGIN_SYMBOL(libraryHandle, "DestroyPlugin");
    PluginGetInfoFunc getInfoFunc = (PluginGetInfoFunc)PLUGIN_SYMBOL(libraryHandle, "GetPluginInfo");
    
    if (!createFunc || !destroyFunc) {
        Core::Log::ErrorFmt("Plugin %s does not export required functions (CreatePlugin/DestroyPlugin)", path.c_str());
        PLUGIN_UNLOAD(libraryHandle);
        return nullptr;
    }
    
    // Get plugin info
    PluginInfo info;
    if (getInfoFunc) {
        info = getInfoFunc();
    } else {
        // Use default info
        info.name = pluginName;
        info.path = path;
    }
    
    // Create plugin instance
    IPlugin* plugin = createFunc();
    if (!plugin) {
        Core::Log::ErrorFmt("Failed to create plugin instance: %s", path.c_str());
        PLUGIN_UNLOAD(libraryHandle);
        return nullptr;
    }
    
    // Initialize plugin
    if (!plugin->Initialize()) {
        Core::Log::ErrorFmt("Failed to initialize plugin: %s", info.name.c_str());
        destroyFunc(plugin);
        PLUGIN_UNLOAD(libraryHandle);
        return nullptr;
    }
    
    // Create handle
    auto handle = std::make_shared<PluginHandle>(libraryHandle, plugin, info);
    
    // Store plugin
    m_plugins[pluginName] = handle;
    
    Core::Log::InfoFmt("Plugin loaded: %s (v%s)", info.name.c_str(), info.version.ToString().c_str());
    
    return handle;
}

void PluginManager::UnloadPlugin(std::shared_ptr<PluginHandle> handle) {
    if (!handle || !handle->IsLoaded()) {
        return;
    }
    
    const PluginInfo& info = handle->GetInfo();
    std::string pluginName = info.name;
    
    // Shutdown plugin
    IPlugin* plugin = handle->GetPlugin();
    if (plugin) {
        plugin->Shutdown();
    }
    
    // Get destroy function
    void* libraryHandle = handle->GetLibraryHandle();
    PluginDestroyFunc destroyFunc = (PluginDestroyFunc)PLUGIN_SYMBOL(libraryHandle, "DestroyPlugin");
    if (destroyFunc && plugin) {
        destroyFunc(plugin);
    }
    
    // Unload library
    PLUGIN_UNLOAD(libraryHandle);
    
    // Remove from map
    m_plugins.erase(pluginName);
    
    Core::Log::InfoFmt("Plugin unloaded: %s", pluginName.c_str());
}

std::shared_ptr<PluginHandle> PluginManager::GetPlugin(const std::string& name) {
    auto it = m_plugins.find(name);
    if (it != m_plugins.end()) {
        return it->second;
    }
    return nullptr;
}

std::vector<std::shared_ptr<PluginHandle>> PluginManager::GetAllPlugins() const {
    std::vector<std::shared_ptr<PluginHandle>> plugins;
    plugins.reserve(m_plugins.size());
    for (const auto& pair : m_plugins) {
        plugins.push_back(pair.second);
    }
    return plugins;
}

bool PluginManager::IsPluginLoaded(const std::string& name) const {
    return m_plugins.find(name) != m_plugins.end();
}

void PluginManager::UpdatePlugins(double deltaTime) {
    for (auto& pair : m_plugins) {
        auto& handle = pair.second;
        if (handle && handle->IsLoaded()) {
            IPlugin* plugin = handle->GetPlugin();
            if (plugin && plugin->IsEnabled()) {
                plugin->Update(deltaTime);
            }
        }
    }
}

void PluginManager::ShutdownAll() {
    // Create a copy of handles to avoid iterator invalidation
    std::vector<std::shared_ptr<PluginHandle>> handles;
    handles.reserve(m_plugins.size());
    for (const auto& pair : m_plugins) {
        handles.push_back(pair.second);
    }
    
    // Unload all plugins
    for (auto& handle : handles) {
        UnloadPlugin(handle);
    }
    
    m_plugins.clear();
}

size_t PluginManager::LoadPluginsFromDirectory(const std::string& directory) {
    namespace fs = ::std::filesystem;
    
    if (!fs::exists(directory) || !fs::is_directory(directory)) {
        Core::Log::WarningFmt("Plugin directory does not exist: %s", directory.c_str());
        return 0;
    }
    
    size_t loadedCount = 0;
    
    try {
        for (const auto& entry : fs::directory_iterator(directory)) {
            if (entry.is_regular_file()) {
                std::string extension = entry.path().extension().string();
                if (extension == PLUGIN_EXTENSION) {
                    auto handle = LoadPlugin(entry.path().string());
                    if (handle) {
                        loadedCount++;
                    }
                }
            }
        }
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("Error loading plugins from directory %s: %s", directory.c_str(), e.what());
    }
    
    return loadedCount;
}

void PluginManager::AddSearchPath(const std::string& path) {
    namespace fs = ::std::filesystem;
    
    if (fs::exists(path) && fs::is_directory(path)) {
        auto it = std::find(m_searchPaths.begin(), m_searchPaths.end(), path);
        if (it == m_searchPaths.end()) {
            m_searchPaths.push_back(path);
        }
    }
}

void PluginManager::RemoveSearchPath(const std::string& path) {
    auto it = std::find(m_searchPaths.begin(), m_searchPaths.end(), path);
    if (it != m_searchPaths.end()) {
        m_searchPaths.erase(it);
    }
}

// PluginHandle implementation
PluginHandle::PluginHandle(void* libraryHandle, IPlugin* plugin, const PluginInfo& info)
    : m_libraryHandle(libraryHandle)
    , m_plugin(plugin)
    , m_info(info)
{
}

PluginHandle::~PluginHandle() {
    // PluginManager will handle cleanup
    m_libraryHandle = nullptr;
    m_plugin = nullptr;
}

} // namespace Engine::Core::Plugin
