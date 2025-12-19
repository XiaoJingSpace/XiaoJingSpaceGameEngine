#include "Component.h"
#include "../GameObject/GameObject.h"

namespace Engine {

Component::Component() : m_enabled(true), m_isDestroyed(false) {
}

Component::~Component() {
}

void Component::SetEnabled(bool enabled) {
    if (m_enabled == enabled) {
        return;
    }
    
    bool wasEnabled = m_enabled;
    m_enabled = enabled;
    
    // Call lifecycle methods
    if (enabled && !wasEnabled) {
        OnEnable();
    } else if (!enabled && wasEnabled) {
        OnDisable();
    }
}

} // namespace Engine
