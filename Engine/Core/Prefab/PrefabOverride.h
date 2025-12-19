#pragma once

#include "../Utils/GUID.h"
#include <string>
#include <map>
#include <any>
#include <vector>

namespace Engine {
namespace Core {

/**
 * @brief Prefab Override
 * 
 * Represents a modification to a prefab instance
 */
struct PrefabOverride {
    enum class OverrideType {
        Property,      // Property value override
        ComponentAdd,  // Component added
        ComponentRemove, // Component removed
        GameObjectAdd, // Child GameObject added
        GameObjectRemove // Child GameObject removed
    };
    
    OverrideType type;
    std::string path;  // Path to the object (e.g., "Transform", "Components[0]")
    std::string propertyName;  // Property name (for Property type)
    std::any value;  // Override value
    
    PrefabOverride() = default;
    PrefabOverride(OverrideType t, const std::string& p) 
        : type(t), path(p) {}
    PrefabOverride(OverrideType t, const std::string& p, const std::string& prop, const std::any& v)
        : type(t), path(p), propertyName(prop), value(v) {}
};

/**
 * @brief Prefab Override Manager
 * 
 * Tracks and manages overrides for a prefab instance
 */
class PrefabOverrideManager {
public:
    PrefabOverrideManager();
    ~PrefabOverrideManager() = default;
    
    /**
     * @brief Add override
     */
    void AddOverride(const PrefabOverride& override);
    
    /**
     * @brief Remove override
     */
    void RemoveOverride(const std::string& path, const std::string& propertyName = "");
    
    /**
     * @brief Get all overrides
     */
    const std::vector<PrefabOverride>& GetOverrides() const { return m_overrides; }
    
    /**
     * @brief Clear all overrides
     */
    void Clear();
    
    /**
     * @brief Check if path has overrides
     */
    bool HasOverride(const std::string& path, const std::string& propertyName = "") const;
    
    /**
     * @brief Get override value
     */
    std::any GetOverrideValue(const std::string& path, const std::string& propertyName) const;

private:
    std::vector<PrefabOverride> m_overrides;
};

} // namespace Core
} // namespace Engine
