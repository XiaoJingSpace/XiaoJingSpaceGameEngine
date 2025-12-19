#pragma once

#include <string>
#include <cstdint>

namespace Engine::Core::Plugin {

/**
 * @brief Plugin version structure
 */
struct PluginVersion {
    uint32_t major = 1;
    uint32_t minor = 0;
    uint32_t patch = 0;
    
    PluginVersion() = default;
    PluginVersion(uint32_t mj, uint32_t mn, uint32_t pt)
        : major(mj), minor(mn), patch(pt) {}
    
    bool operator==(const PluginVersion& other) const {
        return major == other.major && minor == other.minor && patch == other.patch;
    }
    
    bool operator<(const PluginVersion& other) const {
        if (major != other.major) return major < other.major;
        if (minor != other.minor) return minor < other.minor;
        return patch < other.patch;
    }
    
    std::string ToString() const {
        return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
    }
};

/**
 * @brief Plugin information
 */
struct PluginInfo {
    std::string name;           // Plugin name
    std::string description;    // Plugin description
    std::string author;         // Plugin author
    PluginVersion version;      // Plugin version
    PluginVersion engineVersion; // Required engine version
    std::string path;           // Plugin file path
};

/**
 * @brief Plugin interface
 * 
 * All plugins must implement this interface
 */
class IPlugin {
public:
    virtual ~IPlugin() = default;
    
    /**
     * @brief Initialize plugin
     * @return true if initialization successful
     */
    virtual bool Initialize() = 0;
    
    /**
     * @brief Shutdown plugin
     */
    virtual void Shutdown() = 0;
    
    /**
     * @brief Get plugin information
     */
    virtual PluginInfo GetInfo() const = 0;
    
    /**
     * @brief Update plugin (called every frame)
     * @param deltaTime Time since last update
     */
    virtual void Update(double deltaTime) {}
    
    /**
     * @brief Check if plugin is enabled
     */
    virtual bool IsEnabled() const { return m_enabled; }
    
    /**
     * @brief Set plugin enabled state
     */
    virtual void SetEnabled(bool enabled) { m_enabled = enabled; }

protected:
    bool m_enabled = true;
};

} // namespace Engine::Core::Plugin
