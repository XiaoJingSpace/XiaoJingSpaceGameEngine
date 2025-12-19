#include "Scene.h"
#include "../Scripting/ScriptingBridge.h"
#include <algorithm>
#include <functional>

namespace Engine {

Scene::Scene(const std::string& name)
    : m_name(name)
    , m_loaded(true)
    , m_started(false)
{
}

Scene::~Scene() {
    // Destroy all GameObjects
    for (GameObject* obj : m_gameObjects) {
        if (obj) {
            delete obj;
        }
    }
    m_gameObjects.clear();
}

GameObject* Scene::CreateGameObject(const std::string& name) {
    GameObject* obj = new GameObject(&m_world, this);
    obj->SetName(name);
    m_gameObjects.push_back(obj);
    return obj;
}

void Scene::DestroyGameObject(GameObject* gameObject) {
    if (!gameObject) {
        return;
    }
    
    // Collect all descendants to remove from scene list
    // (GameObject destructor will delete them, but we need to remove them from our list first)
    std::vector<GameObject*> descendants;
    std::function<void(GameObject*)> collectDescendants = [&](GameObject* obj) {
        for (size_t i = 0; i < obj->GetChildCount(); ++i) {
            GameObject* child = obj->GetChild(i);
            if (child) {
                descendants.push_back(child);
                collectDescendants(child);
            }
        }
    };
    collectDescendants(gameObject);
    
    // Remove all descendants from scene list
    for (GameObject* descendant : descendants) {
        auto it = std::find(m_gameObjects.begin(), m_gameObjects.end(), descendant);
        if (it != m_gameObjects.end()) {
            m_gameObjects.erase(it);
        }
    }
    
    // Remove from scene list and delete
    // (destructor will handle deleting children)
    auto it = std::find(m_gameObjects.begin(), m_gameObjects.end(), gameObject);
    if (it != m_gameObjects.end()) {
        m_gameObjects.erase(it);
        delete gameObject;
    }
}

GameObject* Scene::FindGameObject(const std::string& name) const {
    for (GameObject* obj : m_gameObjects) {
        if (obj && obj->GetName() == name) {
            return obj;
        }
    }
    return nullptr;
}

std::vector<GameObject*> Scene::FindGameObjectsWithTag(const std::string& tag) const {
    std::vector<GameObject*> result;
    for (GameObject* obj : m_gameObjects) {
        if (obj && obj->GetTag() == tag) {
            result.push_back(obj);
        }
    }
    return result;
}

GameObject* Scene::FindGameObjectWithTag(const std::string& tag) const {
    for (GameObject* obj : m_gameObjects) {
        if (obj && obj->GetTag() == tag) {
            return obj;
        }
    }
    return nullptr;
}

std::vector<GameObject*> Scene::GetRootGameObjects() const {
    std::vector<GameObject*> result;
    for (GameObject* obj : m_gameObjects) {
        if (obj && obj->GetParent() == nullptr) {
            result.push_back(obj);
        }
    }
    return result;
}

void Scene::InitializeScripts() {
    // Initialize C# MonoBehaviour components (Awake + OnEnable)
    // This should be called after scene is loaded and GameObjects are created
    ScriptingBridge::InitializeComponents();
}

void Scene::Start() {
    if (m_started) {
        return;
    }
    
    m_started = true;
    
    // Start all root GameObjects (C++ components)
    std::vector<GameObject*> roots = GetRootGameObjects();
    for (GameObject* obj : roots) {
        if (obj && obj->IsActive()) {
            obj->Start();
        }
    }
    
    // Start C# MonoBehaviour components
    ScriptingBridge::StartComponents();
    
    // Update ECS systems
    m_world.UpdateSystems(0.0);
}

void Scene::FixedUpdate(double fixedDeltaTime) {
    if (!m_loaded) {
        return;
    }
    
    // FixedUpdate C# MonoBehaviour components (physics)
    ScriptingBridge::FixedUpdateComponents();
    
    // Note: C++ components don't have FixedUpdate in the current design
    // If needed, add FixedUpdate to Component base class
}

void Scene::Update(double deltaTime) {
    if (!m_loaded) {
        return;
    }
    
    // Update all root GameObjects (C++ components)
    std::vector<GameObject*> roots = GetRootGameObjects();
    for (GameObject* obj : roots) {
        if (obj) {
            obj->Update(deltaTime);
        }
    }
    
    // Update C# MonoBehaviour components
    ScriptingBridge::UpdateComponents();
    
    // Update ECS systems
    m_world.UpdateSystems(deltaTime);
}

void Scene::LateUpdate(double deltaTime) {
    if (!m_loaded) {
        return;
    }
    
    // Late update all root GameObjects (C++ components)
    std::vector<GameObject*> roots = GetRootGameObjects();
    for (GameObject* obj : roots) {
        if (obj) {
            obj->LateUpdate(deltaTime);
        }
    }
    
    // LateUpdate C# MonoBehaviour components
    ScriptingBridge::LateUpdateComponents();
}

void Scene::OnGUI() {
    if (!m_loaded) {
        return;
    }
    
    // OnGUI for C# MonoBehaviour components
    ScriptingBridge::OnGUIComponents();
    
    // Destroy marked C# components at end of frame
    ScriptingBridge::DestroyComponents();
}

} // namespace Engine
