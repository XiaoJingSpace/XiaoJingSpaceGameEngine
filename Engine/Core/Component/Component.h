#pragma once

#include "../ECS/Component.h"
#include "../ECS/World.h"
#include "../ECS/Types.h"
#include <string>

// Forward declaration
namespace Engine {
    class GameObject;
}

namespace Engine {

/**
 * @brief Base class for all Unity-style components
 * 
 * This is the Unity-style component interface that wraps ECS components.
 * Components can be attached to GameObjects and have lifecycle methods.
 */
class Component {
public:
    Component();
    virtual ~Component();

    // Lifecycle methods (Unity-style)
    virtual void Awake() {}
    virtual void OnEnable() {}
    virtual void Start() {}
    virtual void Update(double deltaTime) {}
    virtual void LateUpdate(double deltaTime) {}
    virtual void OnDisable() {}
    virtual void OnDestroy() {}

    // Component properties
    GameObject* GetGameObject() const { return m_gameObject; }
    void SetGameObject(GameObject* gameObject) { m_gameObject = gameObject; }

    bool IsEnabled() const { return m_enabled; }
    void SetEnabled(bool enabled);

    std::string GetName() const { return m_name; }
    void SetName(const std::string& name) { m_name = name; }

    // Destruction check (for C# scripting)
    bool IsDestroyed() const { return m_isDestroyed; }
    void MarkForDestroy() { m_isDestroyed = true; }

protected:
    GameObject* m_gameObject = nullptr;
    bool m_enabled = true;
    bool m_isDestroyed = false;
    std::string m_name;
};

} // namespace Engine
