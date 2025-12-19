#pragma once

#include "../ECS/World.h"
#include "../ECS/Types.h"
#include "../GameObject/GameObject.h"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

namespace Engine {

/**
 * @brief Scene class (Unity-style)
 * 
 * Manages a collection of GameObjects and their lifecycle.
 */
class Scene {
public:
    Scene(const std::string& name = "New Scene");
    ~Scene();

    // Properties
    std::string GetName() const { return m_name; }
    void SetName(const std::string& name) { m_name = name; }

    bool IsLoaded() const { return m_loaded; }
    void SetLoaded(bool loaded) { m_loaded = loaded; }

    // GameObject management
    GameObject* CreateGameObject(const std::string& name = "GameObject");
    void DestroyGameObject(GameObject* gameObject);
    
    GameObject* FindGameObject(const std::string& name) const;
    std::vector<GameObject*> FindGameObjectsWithTag(const std::string& tag) const;
    GameObject* FindGameObjectWithTag(const std::string& tag) const;

    // Get all GameObjects
    const std::vector<GameObject*>& GetAllGameObjects() const {
        return m_gameObjects;
    }

    // Root GameObjects (no parent)
    std::vector<GameObject*> GetRootGameObjects() const;

    // ECS World
    ECS::World* GetWorld() { return &m_world; }
    const ECS::World* GetWorld() const { return &m_world; }

    // Lifecycle
    void Start();
    void Update(double deltaTime);
    void FixedUpdate(double fixedDeltaTime);
    void LateUpdate(double deltaTime);
    
    // Scripting lifecycle (C# MonoBehaviour)
    void InitializeScripts();  // Call after scene load, before Start
    void OnGUI();               // Call for GUI rendering

private:
    std::string m_name;
    bool m_loaded;
    
    ECS::World m_world;
    std::vector<GameObject*> m_gameObjects;
    
    bool m_started;
};

} // namespace Engine
