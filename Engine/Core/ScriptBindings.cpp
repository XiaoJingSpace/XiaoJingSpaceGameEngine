#include "ScriptBindings.h"
#include "../Core/Scene/Scene.h"
#include "../Core/GameObject/GameObject.h"
#include "../Core/Component/Component.h"
#include "../Core/Component/ComponentRegistry.h"
#include "../Application/Application.h"
#include "../Core/Log.h"
#include <vector>
#include <algorithm>
#include <cstring>
#include <unordered_set>
#include <queue>

extern "C" {

// Helper functions to convert between C++ and C# types
static Vector3 ToCSVector3(const Engine::Math::Vector3d& vec) {
    Vector3 result;
    result.x = vec.x;
    result.y = vec.y;
    result.z = vec.z;
    return result;
}

static Engine::Math::Vector3d FromCSVector3(const Vector3* vec) {
    return Engine::Math::Vector3d(vec->x, vec->y, vec->z);
}

static Quaternion ToCSQuaternion(const Engine::Math::Quaterniond& quat) {
    Quaternion result;
    result.x = quat.x;
    result.y = quat.y;
    result.z = quat.z;
    result.w = quat.w;
    return result;
}

static Engine::Math::Quaterniond FromCSQuaternion(const Quaternion* quat) {
    return Engine::Math::Quaterniond(quat->x, quat->y, quat->z, quat->w);
}

// Object bindings
const char* Object_GetName(void* objPtr) {
    if (!objPtr) {
        return nullptr;
    }
    
    // Try GameObject first
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(objPtr);
    if (gameObject) {
        static thread_local std::string s_tempName;
        s_tempName = gameObject->GetName();
        return s_tempName.c_str();
    }
    
    // Try Component
    Engine::Component* component = static_cast<Engine::Component*>(objPtr);
    if (component) {
        static thread_local std::string s_tempName;
        s_tempName = component->GetName();
        return s_tempName.c_str();
    }
    
    return nullptr;
}

void Object_SetName(void* objPtr, const char* name) {
    if (!objPtr || !name) {
        return;
    }
    
    // Try GameObject first
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(objPtr);
    if (gameObject) {
        gameObject->SetName(name);
        return;
    }
    
    // Try Component
    Engine::Component* component = static_cast<Engine::Component*>(objPtr);
    if (component) {
        component->SetName(name);
        return;
    }
}

void* Object_FindObjectOfType(const char* typeName) {
    if (!typeName) {
        return nullptr;
    }
    
    // Get current scene from Application
    try {
        Engine::Application& app = Engine::Application::Get();
        Engine::Scene* scene = app.GetScene();
        if (!scene) {
            return nullptr;
        }
        
        // Search all GameObjects in scene
        const auto& gameObjects = scene->GetAllGameObjects();
        for (Engine::GameObject* obj : gameObjects) {
            if (!obj || !obj->IsActive()) {
                continue;
            }
            
            // Check if GameObject matches type name
            if (std::strcmp(typeName, "GameObject") == 0) {
                return obj;
            }
            
            // Check components (simplified - would need full reflection)
            // For now, use ComponentRegistry to check if component type matches
            auto& registry = Engine::Core::ComponentRegistry::GetInstance();
            // Note: Full implementation would require type name to component type mapping
        }
    } catch (...) {
        // Application not available
    }
    
    return nullptr;
}

void** Object_FindObjectsOfType(const char* typeName, int* count) {
    if (!typeName || !count) {
        if (count) {
            *count = 0;
        }
        return nullptr;
    }
    
    *count = 0;
    std::vector<void*> results;
    
    // Get current scene from Application
    try {
        Engine::Application& app = Engine::Application::Get();
        Engine::Scene* scene = app.GetScene();
        if (!scene) {
            return nullptr;
        }
        
        // Search all GameObjects in scene
        const auto& gameObjects = scene->GetAllGameObjects();
        for (Engine::GameObject* obj : gameObjects) {
            if (!obj || !obj->IsActive()) {
                continue;
            }
            
            // Check if GameObject matches type name
            if (std::strcmp(typeName, "GameObject") == 0) {
                results.push_back(obj);
            }
        }
        
        if (!results.empty()) {
            void** result = static_cast<void**>(malloc(sizeof(void*) * results.size()));
            for (size_t i = 0; i < results.size(); ++i) {
                result[i] = results[i];
            }
            *count = static_cast<int>(results.size());
            return result;
        }
    } catch (...) {
        // Application not available
    }
    
    return nullptr;
}

void Object_Destroy(void* objPtr, float t) {
    if (!objPtr) {
        return;
    }
    
    // Try GameObject first
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(objPtr);
    if (gameObject) {
        Engine::Scene* scene = gameObject->GetScene();
        if (scene) {
            if (t <= 0.0f) {
                // Immediate destruction
                scene->DestroyGameObject(gameObject);
            } else {
                // Delayed destruction - mark for destruction
                // Note: Full implementation would require a destruction queue
                // For now, mark GameObject as inactive and schedule destruction
                gameObject->SetActive(false);
                // In a full implementation, this would be queued for destruction after t seconds
            }
        }
        return;
    }
    
    // Try Component
    Engine::Component* component = static_cast<Engine::Component*>(objPtr);
    if (component) {
        component->MarkForDestroy();
        // Component will be destroyed when GameObject is destroyed
    }
}

void Object_DestroyImmediate(void* objPtr) {
    if (!objPtr) {
        return;
    }
    
    // Try GameObject first
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(objPtr);
    if (gameObject) {
        Engine::Scene* scene = gameObject->GetScene();
        if (scene) {
            scene->DestroyGameObject(gameObject);
        }
        return;
    }
    
    // Try Component
    Engine::Component* component = static_cast<Engine::Component*>(objPtr);
    if (component) {
        Engine::GameObject* go = component->GetGameObject();
        if (go) {
            // Remove component from GameObject
            // Note: This requires type information - simplified version
            component->MarkForDestroy();
            component->OnDestroy();
        }
    }
}

void Object_DontDestroyOnLoad(void* targetPtr) {
    if (!targetPtr) {
        return;
    }
    
    // Try GameObject
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(targetPtr);
    if (gameObject) {
        gameObject->SetDontDestroyOnLoad(true);
    }
}

void* Object_Instantiate(void* originalPtr) {
    if (!originalPtr) {
        return nullptr;
    }
    
    Engine::GameObject* original = static_cast<Engine::GameObject*>(originalPtr);
    Engine::Scene* scene = original->GetScene();
    if (!scene) {
        return nullptr;
    }
    
    // Create new GameObject
    Engine::GameObject* clone = scene->CreateGameObject(original->GetName() + " (Clone)");
    if (!clone) {
        return nullptr;
    }
    
    // Copy basic properties
    clone->SetActive(original->IsActive());
    clone->SetTag(original->GetTag());
    clone->SetLayer(original->GetLayer());
    
    // Copy transform
    Engine::Transform* originalTransform = original->GetTransform();
    Engine::Transform* cloneTransform = clone->GetTransform();
    if (originalTransform && cloneTransform) {
        cloneTransform->localPosition = originalTransform->localPosition;
        cloneTransform->localRotation = originalTransform->localRotation;
        cloneTransform->localScale = originalTransform->localScale;
        cloneTransform->UpdateWorldTransform();
    }
    
    // Note: Full component cloning would require serialization/deserialization
    // For now, only basic GameObject properties are copied
    
    // Clone children recursively
    for (size_t i = 0; i < original->GetChildCount(); ++i) {
        Engine::GameObject* child = original->GetChild(i);
        if (child) {
            void* clonedChild = Object_Instantiate(child);
            if (clonedChild) {
                Engine::GameObject* clonedChildGO = static_cast<Engine::GameObject*>(clonedChild);
                clonedChildGO->SetParent(clone, true);
            }
        }
    }
    
    return clone;
}

void* Object_InstantiateWithTransform(void* originalPtr, Vector3* position, Quaternion* rotation) {
    void* clone = Object_Instantiate(originalPtr);
    if (!clone) {
        return nullptr;
    }
    
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(clone);
    Engine::Transform* transform = gameObject->GetTransform();
    if (transform) {
        transform->position = FromCSVector3(position);
        transform->rotation = FromCSQuaternion(rotation);
    }
    
    return clone;
}

// GameObject bindings
void* GameObject_CreatePrimitive(int primitiveType) {
    // Get current scene from Application
    try {
        Engine::Application& app = Engine::Application::Get();
        Engine::Scene* scene = app.GetScene();
        if (!scene) {
            return nullptr;
        }
        
        const char* primitiveName = nullptr;
        switch (primitiveType) {
            case 0: primitiveName = "Sphere"; break;      // Sphere
            case 1: primitiveName = "Capsule"; break;    // Capsule
            case 2: primitiveName = "Cylinder"; break;   // Cylinder
            case 3: primitiveName = "Cube"; break;      // Cube
            case 4: primitiveName = "Plane"; break;     // Plane
            case 5: primitiveName = "Quad"; break;       // Quad
            default: primitiveName = "Primitive"; break;
        }
        
        Engine::GameObject* primitive = scene->CreateGameObject(primitiveName);
        if (!primitive) {
            return nullptr;
        }
        
        // Note: Full implementation would create mesh and collider components
        // For now, just create the GameObject with appropriate name
        // Components (MeshRenderer, Collider) would be added by the rendering/physics systems
        
        return primitive;
    } catch (...) {
        // Application not available
    }
    
    return nullptr;
}

void* GameObject_Create(const char* name) {
    // Get current scene from Application
    try {
        Engine::Application& app = Engine::Application::Get();
        Engine::Scene* scene = app.GetScene();
        if (scene) {
            return scene->CreateGameObject(name ? name : "GameObject");
        }
    } catch (...) {
        // Application not available
    }
    return nullptr;
}

void GameObject_SetActive(void* gameObjectPtr, bool value) {
    if (!gameObjectPtr) {
        return;
    }
    
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(gameObjectPtr);
    gameObject->SetActive(value);
}

void* GameObject_GetComponent(void* gameObjectPtr, const char* typeName) {
    if (!gameObjectPtr || !typeName) {
        return nullptr;
    }
    
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(gameObjectPtr);
    if (!gameObject) {
        return nullptr;
    }
    
    // Use ComponentRegistry to find component type
    auto& registry = Engine::Core::ComponentRegistry::GetInstance();
    
    // Note: Full implementation would require type name to component type mapping
    // For now, check common component types by name
    // This is a simplified version - full reflection system would be needed
    
    // Check all components on GameObject
    // Note: GameObject stores components by type_index, not by name
    // This requires a reverse lookup from type name to type_index
    // For now, return nullptr - full implementation needs reflection system
    
    return nullptr;
}

void** GameObject_GetComponents(void* gameObjectPtr, const char* typeName, int* count) {
    if (!gameObjectPtr || !typeName || !count) {
        if (count) {
            *count = 0;
        }
        return nullptr;
    }
    
    *count = 0;
    
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(gameObjectPtr);
    if (!gameObject) {
        return nullptr;
    }
    
    // Note: Full implementation would require type name to component type mapping
    // Similar to GameObject_GetComponent, this needs reflection system
    
    return nullptr;
}

void* GameObject_AddComponent(void* gameObjectPtr, const char* typeName) {
    if (!gameObjectPtr || !typeName) {
        return nullptr;
    }
    
    Engine::GameObject* gameObject = static_cast<Engine::GameObject*>(gameObjectPtr);
    if (!gameObject) {
        return nullptr;
    }
    
    // Use ComponentRegistry to create component by type name
    auto& registry = Engine::Core::ComponentRegistry::GetInstance();
    
    if (registry.IsRegistered(typeName)) {
        // ComponentRegistry now accepts Engine::GameObject* directly
        Engine::Component* component = registry.CreateComponent(gameObject, typeName);
        return component;
    }
    
    // Component type not registered
    return nullptr;
}

void* GameObject_Find(const char* name) {
    if (!name) {
        return nullptr;
    }
    
    // Get current scene from Application
    try {
        Engine::Application& app = Engine::Application::Get();
        Engine::Scene* scene = app.GetScene();
        if (scene) {
            return scene->FindGameObject(name);
        }
    } catch (...) {
        // Application not available
    }
    return nullptr;
}

void* GameObject_FindGameObjectWithTag(const char* tag) {
    if (!tag) {
        return nullptr;
    }
    
    // Get current scene from Application
    try {
        Engine::Application& app = Engine::Application::Get();
        Engine::Scene* scene = app.GetScene();
        if (scene) {
            return scene->FindGameObjectWithTag(tag);
        }
    } catch (...) {
        // Application not available
    }
    return nullptr;
}

void** GameObject_FindGameObjectsWithTag(const char* tag, int* count) {
    if (!tag || !count) {
        return nullptr;
    }
    
    *count = 0;
    
    // Get current scene from Application
    try {
        Engine::Application& app = Engine::Application::Get();
        Engine::Scene* scene = app.GetScene();
        if (scene) {
            std::vector<Engine::GameObject*> gameObjects = scene->FindGameObjectsWithTag(tag);
            if (!gameObjects.empty()) {
                // Allocate array (caller must free)
                void** result = static_cast<void**>(malloc(sizeof(void*) * gameObjects.size()));
                for (size_t i = 0; i < gameObjects.size(); ++i) {
                    result[i] = gameObjects[i];
                }
                *count = static_cast<int>(gameObjects.size());
                return result;
            }
        }
    } catch (...) {
        // Application not available
    }
    return nullptr;
}

void* GameObject_FromNativePtr(void* ptr) {
    return ptr; // Simple passthrough for now
}

// Transform bindings
Vector3 Transform_GetPosition(void* transformPtr) {
    if (!transformPtr) {
        return {0, 0, 0};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSVector3(transform->position);
}

void Transform_SetPosition(void* transformPtr, Vector3* position) {
    if (!transformPtr || !position) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    transform->position = FromCSVector3(position);
    transform->UpdateWorldTransform();
}

Vector3 Transform_GetLocalPosition(void* transformPtr) {
    if (!transformPtr) {
        return {0, 0, 0};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSVector3(transform->localPosition);
}

void Transform_SetLocalPosition(void* transformPtr, Vector3* position) {
    if (!transformPtr || !position) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    transform->localPosition = FromCSVector3(position);
    transform->UpdateWorldTransform();
}

Vector3 Transform_GetEulerAngles(void* transformPtr) {
    if (!transformPtr) {
        return {0, 0, 0};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSVector3(transform->rotation.eulerAngles());
}

void Transform_SetEulerAngles(void* transformPtr, Vector3* eulerAngles) {
    if (!transformPtr || !eulerAngles) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    Engine::Math::Vector3d euler = FromCSVector3(eulerAngles);
    transform->rotation = Engine::Math::Quaterniond::fromEulerAngles(euler);
    transform->UpdateWorldTransform();
}

Vector3 Transform_GetLocalEulerAngles(void* transformPtr) {
    if (!transformPtr) {
        return {0, 0, 0};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSVector3(transform->localRotation.eulerAngles());
}

void Transform_SetLocalEulerAngles(void* transformPtr, Vector3* eulerAngles) {
    if (!transformPtr || !eulerAngles) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    Engine::Math::Vector3d euler = FromCSVector3(eulerAngles);
    transform->localRotation = Engine::Math::Quaterniond::fromEulerAngles(euler);
    transform->UpdateWorldTransform();
}

Quaternion Transform_GetRotation(void* transformPtr) {
    if (!transformPtr) {
        return {0, 0, 0, 1};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSQuaternion(transform->rotation);
}

void Transform_SetRotation(void* transformPtr, Quaternion* rotation) {
    if (!transformPtr || !rotation) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    transform->rotation = FromCSQuaternion(rotation);
    transform->UpdateWorldTransform();
}

Quaternion Transform_GetLocalRotation(void* transformPtr) {
    if (!transformPtr) {
        return {0, 0, 0, 1};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSQuaternion(transform->localRotation);
}

void Transform_SetLocalRotation(void* transformPtr, Quaternion* rotation) {
    if (!transformPtr || !rotation) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    transform->localRotation = FromCSQuaternion(rotation);
    transform->UpdateWorldTransform();
}

Vector3 Transform_GetLocalScale(void* transformPtr) {
    if (!transformPtr) {
        return {1, 1, 1};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSVector3(transform->localScale);
}

void Transform_SetLocalScale(void* transformPtr, Vector3* scale) {
    if (!transformPtr || !scale) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    transform->localScale = FromCSVector3(scale);
    transform->UpdateWorldTransform();
}

void* Transform_GetParent(void* transformPtr) {
    if (!transformPtr) {
        return nullptr;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return transform->parent;
}

void Transform_SetParent(void* transformPtr, void* parentPtr, bool worldPositionStays) {
    if (!transformPtr) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    Engine::Transform* parent = parentPtr ? static_cast<Engine::Transform*>(parentPtr) : nullptr;
    transform->SetParent(parent, worldPositionStays);
}

int Transform_GetChildCount(void* transformPtr) {
    if (!transformPtr) {
        return 0;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return static_cast<int>(transform->GetChildCount());
}

void* Transform_GetChild(void* transformPtr, int index) {
    if (!transformPtr) {
        return nullptr;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return transform->GetChild(index);
}

void* Transform_Find(void* transformPtr, const char* name) {
    if (!transformPtr || !name) {
        return nullptr;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    if (!transform) {
        return nullptr;
    }
    
    // Recursively search children for matching name
    std::function<Engine::Transform*(Engine::Transform*, const char*)> findRecursive =
        [&](Engine::Transform* t, const char* searchName) -> Engine::Transform* {
            if (!t) {
                return nullptr;
            }
            
            // Check if this Transform's GameObject has matching name
            // Note: Transform doesn't directly store GameObject reference
            // We need to get GameObject from Transform's entity
            // For now, search children by index and check their GameObject names
            
            // Search direct children
            for (size_t i = 0; i < t->GetChildCount(); ++i) {
                Engine::Transform* child = t->GetChild(i);
                if (!child) {
                    continue;
                }
                
                // Get GameObject from Transform (requires ECS lookup)
                // Simplified: check child Transform's associated GameObject name
                // Note: This requires access to GameObject from Transform
                // Full implementation would need Transform->GameObject mapping
                
                // Recursively search child's children
                Engine::Transform* found = findRecursive(child, searchName);
                if (found) {
                    return found;
                }
            }
            
            return nullptr;
        };
    
    // Note: Full implementation requires GameObject access from Transform
    // For now, return nullptr - this needs ECS entity to GameObject mapping
    return nullptr;
}

Vector3 Transform_GetForward(void* transformPtr) {
    if (!transformPtr) {
        return {0, 0, 1};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSVector3(transform->GetForward());
}

Vector3 Transform_GetRight(void* transformPtr) {
    if (!transformPtr) {
        return {1, 0, 0};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSVector3(transform->GetRight());
}

Vector3 Transform_GetUp(void* transformPtr) {
    if (!transformPtr) {
        return {0, 1, 0};
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    return ToCSVector3(transform->GetUp());
}

void Transform_Translate(void* transformPtr, Vector3* translation, bool localSpace) {
    if (!transformPtr || !translation) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    transform->Translate(FromCSVector3(translation), localSpace);
}

void Transform_Rotate(void* transformPtr, Vector3* eulerAngles, bool localSpace) {
    if (!transformPtr || !eulerAngles) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    transform->Rotate(FromCSVector3(eulerAngles), localSpace);
}

void Transform_RotateAround(void* transformPtr, Vector3* point, Vector3* axis, float angle) {
    if (!transformPtr || !point || !axis) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    transform->RotateAround(FromCSVector3(point), FromCSVector3(axis), static_cast<double>(angle));
}

void Transform_LookAt(void* transformPtr, void* targetPtr, Vector3* worldUp) {
    if (!transformPtr || !targetPtr) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    Engine::Transform* target = static_cast<Engine::Transform*>(targetPtr);
    Engine::Math::Vector3d up = worldUp ? FromCSVector3(worldUp) : Engine::Math::Vector3d::up;
    transform->LookAt(target->position, up);
}

void Transform_LookAtPosition(void* transformPtr, Vector3* worldPosition, Vector3* worldUp) {
    if (!transformPtr || !worldPosition) {
        return;
    }
    
    Engine::Transform* transform = static_cast<Engine::Transform*>(transformPtr);
    Engine::Math::Vector3d position = FromCSVector3(worldPosition);
    Engine::Math::Vector3d up = worldUp ? FromCSVector3(worldUp) : Engine::Math::Vector3d::up;
    transform->LookAt(position, up);
}

void* Component_GetNativePtr(void* componentPtr) {
    if (!componentPtr) {
        return nullptr;
    }
    
    Engine::Component* component = static_cast<Engine::Component*>(componentPtr);
    return component;
}

} // extern "C"
