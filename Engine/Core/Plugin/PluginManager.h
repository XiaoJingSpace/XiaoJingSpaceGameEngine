#pragma once

#include "IPlugin.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Engine::Core::Plugin {

// Forward declaration
class PluginHandle;

/**
 * @brief Plugin Manager
 * 
 * Manages loading, unloading, and lifecycle of plugins
 */
class PluginManager {
public:
    static PluginManager& GetInstance();
    
    /**
     * @brief Load plugin from file
     * @param path Path to plugin file (.dll/.so/.dylib)
     * @return Plugin handle (nullptr if failed)
     */
    std::shared_ptr<PluginHandle> LoadPlugin(const std::string& path);
    
    /**
     * @brief Unload plugin
     * @param handle Plugin handle
     */
    void UnloadPlugin(std::shared_ptr<PluginHandle> handle);
    
    /**
     * @brief Get plugin by name
     * @param name Plugin name
     * @return Plugin handle (nullptr if not found)
     */
    std::shared_ptr<PluginHandle> GetPlugin(const std::string& name);
    
    /**
     * @brief Get all loaded plugins
     */
    std::vector<std::shared_ptr<PluginHandle>> GetAllPlugins() const;
    
    /**
     * @brief Check if plugin is loaded
     * @param name Plugin name
     * @return true if loaded
     */
    bool IsPluginLoaded(const std::string& name) const;
    
    /**
     * @brief Update all plugins
     * @param deltaTime Time since last update
     */
    void UpdatePlugins(double deltaTime);
    
    /**
     * @brief Shutdown all plugins
     */
    void ShutdownAll();
    
    /**
     * @brief Load plugins from directory
     * @param directory Directory containing plugin files
     * @return Number of plugins loaded
     */
    size_t LoadPluginsFromDirectory(const std::string& directory);
    
    /**
     * @brief Get plugin search paths
     */
    std::vector<std::string> GetSearchPaths() const { return m_searchPaths; }
    
    /**
     * @brief Add plugin search path
     */
    void AddSearchPath(const std::string& path);
    
    /**
     * @brief Remove plugin search path
     */
    void RemoveSearchPath(const std::string& path);

private:
    PluginManager() = default;
    ~PluginManager();
    PluginManager(const PluginManager&) = delete;
    PluginManager& operator=(const PluginManager&) = delete;
    
    std::unordered_map<std::string, std::shared_ptr<PluginHandle>> m_plugins;
    std::vector<std::string> m_searchPaths;
};

/**
 * @brief Plugin Handle
 * 
 * Wraps a loaded plugin instance
 */
class PluginHandle {
public:
    PluginHandle(void* libraryHandle, IPlugin* plugin, const PluginInfo& info);
    ~PluginHandle();
    
    // Non-copyable, movable
    PluginHandle(const PluginHandle&) = delete;
    PluginHandle& operator=(const PluginHandle&) = delete;
    PluginHandle(PluginHandle&&) = default;
    PluginHandle& operator=(PluginHandle&&) = default;
    
    /**
     * @brief Get plugin instance
     */
    IPlugin* GetPlugin() const { return m_plugin; }
    
    /**
     * @brief Get plugin information
     */
    const PluginInfo& GetInfo() const { return m_info; }
    
    /**
     * @brief Check if plugin is loaded
     */
    bool IsLoaded() const { return m_libraryHandle != nullptr && m_plugin != nullptr; }
    
    /**
     * @brief Get library handle (for advanced usage)
     */
    void* GetLibraryHandle() const { return m_libraryHandle; }

private:
    void* m_libraryHandle;  // Platform-specific library handle
    IPlugin* m_plugin;     // Plugin instance
    PluginInfo m_info;     // Plugin information
};

} // namespace Engine::Core::Plugin
