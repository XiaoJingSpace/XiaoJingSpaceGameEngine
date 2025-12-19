#include "PrefabOverride.h"
#include <algorithm>

namespace Engine {
namespace Core {

PrefabOverrideManager::PrefabOverrideManager() {
}

void PrefabOverrideManager::AddOverride(const PrefabOverride& override) {
    // Check if override already exists
    auto it = std::find_if(m_overrides.begin(), m_overrides.end(),
        [&override](const PrefabOverride& o) {
            return o.path == override.path && o.propertyName == override.propertyName;
        });
    
    if (it != m_overrides.end()) {
        *it = override;  // Update existing override
    } else {
        m_overrides.push_back(override);
    }
}

void PrefabOverrideManager::RemoveOverride(const std::string& path, const std::string& propertyName) {
    m_overrides.erase(
        std::remove_if(m_overrides.begin(), m_overrides.end(),
            [&path, &propertyName](const PrefabOverride& o) {
                return o.path == path && o.propertyName == propertyName;
            }),
        m_overrides.end()
    );
}

void PrefabOverrideManager::Clear() {
    m_overrides.clear();
}

bool PrefabOverrideManager::HasOverride(const std::string& path, const std::string& propertyName) const {
    return std::any_of(m_overrides.begin(), m_overrides.end(),
        [&path, &propertyName](const PrefabOverride& o) {
            return o.path == path && o.propertyName == propertyName;
        });
}

std::any PrefabOverrideManager::GetOverrideValue(const std::string& path, const std::string& propertyName) const {
    auto it = std::find_if(m_overrides.begin(), m_overrides.end(),
        [&path, &propertyName](const PrefabOverride& o) {
            return o.path == path && o.propertyName == propertyName;
        });
    
    if (it != m_overrides.end()) {
        return it->value;
    }
    
    return std::any();
}

} // namespace Core
} // namespace Engine
