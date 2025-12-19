#include "EditorAPI.h"
#include "../UndoCommands.h"
#include "../UndoSystem.h"
#include "../../Core/Scene/Scene.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Component/Component.h"
#include "../../Core/Component/ComponentRegistry.h"
#include "../../Core/Transform/Transform.h"
#include "../../Core/Math/Bounds.h"
#include "../../Systems/Rendering/Camera.h"
#include "../../Systems/Rendering/Light.h"
#include "../../Systems/Rendering/MeshRenderer.h"
#include "../../Systems/Physics/Rigidbody.h"
#include "../../Systems/Physics/BoxCollider.h"
#include "../../Systems/Physics/SphereCollider.h"
#include "../../Systems/Physics/CapsuleCollider.h"
#include "../../Systems/Physics/MeshCollider.h"
#include "../SelectionManager.h"
#include "../../Core/Log.h"
#include <algorithm>
#include <typeinfo>
#include <typeindex>
#include <limits>

namespace Engine {
namespace UI {

// Static scene pointer (set by EditorUI)
static Scene* s_currentScene = nullptr;

// Helper function to convert EntityID to GameObject*
static GameObject* EntityIdToGameObject(EntityID entityId) {
    if (!s_currentScene || entityId == 0) {
        return nullptr;
    }
    
    // Search through all GameObjects in the scene
    const auto& allObjects = s_currentScene->GetAllGameObjects();
    for (GameObject* obj : allObjects) {
        if (obj && obj->GetEntity() == static_cast<ECS::Entity>(entityId)) {
            return obj;
        }
    }
    
    return nullptr;
}

// Helper function to convert GameObject* to EntityID
static EntityID GameObjectToEntityId(GameObject* obj) {
    if (!obj) {
        return 0;
    }
    return static_cast<EntityID>(obj->GetEntity());
}

// ========== Scene Management ==========

void EditorAPI::SetCurrentScene(Scene* scene) {
    s_currentScene = scene;
}

Scene* EditorAPI::GetCurrentScene() {
    return s_currentScene;
}

// ========== Scene API ==========

std::vector<EditorAPI::GameObjectInfo> EditorAPI::GetRootGameObjects() {
    std::vector<GameObjectInfo> result;
    
    if (!s_currentScene) {
        return result;
    }
    
    auto rootObjects = s_currentScene->GetRootGameObjects();
    for (GameObject* obj : rootObjects) {
        if (!obj) continue;
        
        GameObjectInfo info;
        info.entityId = GameObjectToEntityId(obj);
        info.name = obj->GetName();
        info.active = obj->IsActive();
        
        GameObject* parent = obj->GetParent();
        info.parentId = parent ? GameObjectToEntityId(parent) : 0;
        
        // Get children
        size_t childCount = obj->GetChildCount();
        for (size_t i = 0; i < childCount; ++i) {
            GameObject* child = obj->GetChild(i);
            if (child) {
                info.children.push_back(GameObjectToEntityId(child));
            }
        }
        
        result.push_back(info);
    }
    
    return result;
}

EditorAPI::GameObjectInfo EditorAPI::GetGameObjectInfo(EntityID entityId) {
    GameObjectInfo info;
    info.entityId = 0;
    
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) {
        return info;
    }
    
    info.entityId = entityId;
    info.name = obj->GetName();
    info.active = obj->IsActive();
    
    GameObject* parent = obj->GetParent();
    info.parentId = parent ? GameObjectToEntityId(parent) : 0;
    
    // Get children
    size_t childCount = obj->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        GameObject* child = obj->GetChild(i);
        if (child) {
            info.children.push_back(GameObjectToEntityId(child));
        }
    }
    
    return info;
}

std::vector<EditorAPI::GameObjectInfo> EditorAPI::GetGameObjectChildren(EntityID entityId) {
    std::vector<GameObjectInfo> result;
    
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) {
        return result;
    }
    
    size_t childCount = obj->GetChildCount();
    for (size_t i = 0; i < childCount; ++i) {
        GameObject* child = obj->GetChild(i);
        if (child) {
            result.push_back(GetGameObjectInfo(GameObjectToEntityId(child)));
        }
    }
    
    return result;
}

// ========== Selection API ==========

EntityID EditorAPI::GetSelectedGameObject() {
    return SelectionManager::GetInstance().GetSelected();
}

void EditorAPI::SetSelectedGameObject(EntityID entityId) {
    SelectionManager::GetInstance().SetSelected(entityId);
}

void EditorAPI::ClearSelection() {
    SelectionManager::GetInstance().ClearSelection();
}

// ========== Component API ==========

std::vector<EditorAPI::ComponentInfo> EditorAPI::GetGameObjectComponents(EntityID entityId) {
    std::vector<ComponentInfo> result;
    
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) {
        return result;
    }
    
    // Get Transform component (always present)
    Transform* transform = obj->GetTransform();
    if (transform) {
        ComponentInfo info;
        info.handle = ComponentHandle(transform);
        info.typeName = "Transform";
        info.enabled = true; // Transform is always enabled
        result.push_back(info);
    }
    
    // Get all other components
    // Use ComponentRegistry to get type names
    auto& registry = Core::ComponentRegistry::GetInstance();
    
    // Access GameObject's internal component map
    // Note: This is a workaround since GameObject doesn't expose GetAllComponents
    // In a full implementation, GameObject would have GetAllComponents() method
    
    // Try to get common component types
    auto* camera = obj->GetComponent<Systems::Rendering::Camera>();
    if (camera) {
        ComponentInfo info;
        info.handle = ComponentHandle(camera);
        info.typeName = "Camera";
        info.enabled = camera->IsEnabled();
        result.push_back(info);
    }
    
    auto* light = obj->GetComponent<Systems::Rendering::Light>();
    if (light) {
        ComponentInfo info;
        info.handle = ComponentHandle(light);
        info.typeName = "Light";
        info.enabled = light->IsEnabled();
        result.push_back(info);
    }
    
    auto* meshRenderer = obj->GetComponent<Systems::Rendering::MeshRenderer>();
    if (meshRenderer) {
        ComponentInfo info;
        info.handle = ComponentHandle(meshRenderer);
        info.typeName = "MeshRenderer";
        info.enabled = meshRenderer->GetEnabled();
        result.push_back(info);
    }
    
    auto* rigidbody = obj->GetComponent<Systems::Physics::Rigidbody>();
    if (rigidbody) {
        ComponentInfo info;
        info.handle = ComponentHandle(rigidbody);
        info.typeName = "Rigidbody";
        info.enabled = rigidbody->IsEnabled();
        result.push_back(info);
    }
    
    // Check for colliders
    auto* boxCollider = obj->GetComponent<Systems::Physics::BoxCollider>();
    if (boxCollider) {
        ComponentInfo info;
        info.handle = ComponentHandle(boxCollider);
        info.typeName = "BoxCollider";
        info.enabled = boxCollider->GetEnabled();
        result.push_back(info);
    }
    
    auto* sphereCollider = obj->GetComponent<Systems::Physics::SphereCollider>();
    if (sphereCollider) {
        ComponentInfo info;
        info.handle = ComponentHandle(sphereCollider);
        info.typeName = "SphereCollider";
        info.enabled = sphereCollider->GetEnabled();
        result.push_back(info);
    }
    
    auto* capsuleCollider = obj->GetComponent<Systems::Physics::CapsuleCollider>();
    if (capsuleCollider) {
        ComponentInfo info;
        info.handle = ComponentHandle(capsuleCollider);
        info.typeName = "CapsuleCollider";
        info.enabled = capsuleCollider->GetEnabled();
        result.push_back(info);
    }
    
    auto* meshCollider = obj->GetComponent<Systems::Physics::MeshCollider>();
    if (meshCollider) {
        ComponentInfo info;
        info.handle = ComponentHandle(meshCollider);
        info.typeName = "MeshCollider";
        info.enabled = meshCollider->GetEnabled();
        result.push_back(info);
    }
    
    return result;
}

EditorAPI::TransformInfo EditorAPI::GetTransformInfo(EntityID entityId) {
    TransformInfo info = {};
    
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) {
        return info;
    }
    
    Transform* transform = obj->GetTransform();
    if (!transform) {
        return info;
    }
    
    // Position
    info.position[0] = transform->localPosition.x;
    info.position[1] = transform->localPosition.y;
    info.position[2] = transform->localPosition.z;
    
    // Rotation (quaternion)
    info.rotation[0] = transform->localRotation.x;
    info.rotation[1] = transform->localRotation.y;
    info.rotation[2] = transform->localRotation.z;
    info.rotation[3] = transform->localRotation.w;
    
    // Scale
    info.scale[0] = transform->localScale.x;
    info.scale[1] = transform->localScale.y;
    info.scale[2] = transform->localScale.z;
    
    return info;
}

// ========== Property Editing API ==========

void EditorAPI::SetGameObjectName(EntityID entityId, const std::string& name) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (obj) {
        obj->SetName(name);
    }
}

void EditorAPI::SetGameObjectActive(EntityID entityId, bool active) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (obj) {
        obj->SetActive(active);
    }
}

void EditorAPI::SetTransformPosition(EntityID entityId, double x, double y, double z) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) return;
    
    Transform* transform = obj->GetTransform();
    if (transform) {
        transform->localPosition.x = x;
        transform->localPosition.y = y;
        transform->localPosition.z = z;
        transform->UpdateWorldTransform();
    }
}

void EditorAPI::SetTransformRotation(EntityID entityId, double x, double y, double z) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) return;
    
    Transform* transform = obj->GetTransform();
    if (transform) {
        // Convert Euler angles (in degrees) to quaternion
        Math::Vector3d euler(x, y, z);
        transform->localRotation = Math::Quaterniond::fromEulerAngles(euler);
        transform->UpdateWorldTransform();
    }
}

void EditorAPI::SetTransformScale(EntityID entityId, double x, double y, double z) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) return;
    
    Transform* transform = obj->GetTransform();
    if (transform) {
        transform->localScale.x = x;
        transform->localScale.y = y;
        transform->localScale.z = z;
        transform->UpdateWorldTransform();
    }
}

// ========== Component Management API ==========

ComponentHandle EditorAPI::AddComponent(EntityID entityId, const std::string& componentType) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) {
        return ComponentHandle();
    }
    
    // Use ComponentRegistry to create component
    auto& registry = Core::ComponentRegistry::GetInstance();
    Component* component = registry.CreateComponent(obj, componentType);
    
    if (component) {
        Core::Log::InfoFmt("Added component %s to GameObject %s", 
            componentType.c_str(), obj->GetName().c_str());
    } else {
        Core::Log::WarningFmt("Failed to add component %s - type may not be registered", 
            componentType.c_str());
    }
    
    return ComponentHandle(component);
}

void EditorAPI::RemoveComponent(EntityID entityId, ComponentHandle componentHandle) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj || !componentHandle.IsValid()) {
        return;
    }
    
    Component* component = static_cast<Component*>(componentHandle.ptr);
    if (!component) {
        return;
    }
    
    // Get component type and remove it
    // Since we don't have reflection, we'll need to check known types
    // For now, we can't remove components without knowing their type
    // TODO: Implement component removal with type information
    
    // Note: Transform cannot be removed
    if (component == obj->GetTransform()) {
        return;
    }
}

std::vector<std::string> EditorAPI::GetAvailableComponentTypes() {
    std::vector<std::string> types;
    
    // Basic component types (hardcoded list for now)
    // In a full implementation, ComponentRegistry would provide this list
    types.push_back("MeshFilter");
    types.push_back("MeshRenderer");
    types.push_back("Camera");
    types.push_back("Light");
    types.push_back("Rigidbody");
    types.push_back("BoxCollider");
    types.push_back("SphereCollider");
    types.push_back("CapsuleCollider");
    types.push_back("MeshCollider");
    
    return types;
}

// ========== Hierarchy API ==========

void EditorAPI::SetParent(EntityID childId, EntityID parentId) {
    GameObject* child = EntityIdToGameObject(childId);
    GameObject* parent = EntityIdToGameObject(parentId);
    
    if (child) {
        EntityID oldParentId = 0;
        GameObject* oldParent = child->GetParent();
        if (oldParent) {
            oldParentId = GameObjectToEntityId(oldParent);
        }
        
        if (parent) {
            child->SetParent(parent, true);
        } else {
            child->SetParent(nullptr, true);
        }
        
        // Create undo command
        auto command = std::make_unique<SetParentUndoCommand>(childId, oldParentId, parentId);
        UndoSystem::GetInstance().ExecuteCommand(std::move(command));
    }
}

void EditorAPI::RemoveParent(EntityID entityId) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (obj) {
        EntityID oldParentId = 0;
        GameObject* oldParent = obj->GetParent();
        if (oldParent) {
            oldParentId = GameObjectToEntityId(oldParent);
        }
        
        obj->SetParent(nullptr, true);
        
        // Create undo command
        auto command = std::make_unique<SetParentUndoCommand>(entityId, oldParentId, 0);
        UndoSystem::GetInstance().ExecuteCommand(std::move(command));
    }
}

void EditorAPI::CenterOnChildren(EntityID entityId) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj) {
        return;
    }
    
    size_t childCount = obj->GetChildCount();
    if (childCount == 0) {
        Core::Log::Warning("GameObject has no children to center on");
        return;
    }
    
    // Calculate bounds of all children
    Math::Vector3d minBounds = Math::Vector3d(std::numeric_limits<double>::max());
    Math::Vector3d maxBounds = Math::Vector3d(std::numeric_limits<double>::lowest());
    
    bool hasValidBounds = false;
    for (size_t i = 0; i < childCount; ++i) {
        GameObject* child = obj->GetChild(i);
        if (!child || !child->IsActive()) {
            continue;
        }
        
        Transform* childTransform = child->GetTransform();
        if (childTransform) {
            // Get world position from Transform
            Math::Vector3d childPos = childTransform->position;
            minBounds.x = std::min(minBounds.x, childPos.x);
            minBounds.y = std::min(minBounds.y, childPos.y);
            minBounds.z = std::min(minBounds.z, childPos.z);
            maxBounds.x = std::max(maxBounds.x, childPos.x);
            maxBounds.y = std::max(maxBounds.y, childPos.y);
            maxBounds.z = std::max(maxBounds.z, childPos.z);
            hasValidBounds = true;
        }
    }
    
    if (!hasValidBounds) {
        Core::Log::Warning("No valid children bounds found");
        return;
    }
    
    // Calculate center
    Math::Vector3d center = (minBounds + maxBounds) * 0.5;
    
    // Get current transform
    Transform* transform = obj->GetTransform();
    if (!transform) {
        return;
    }
    
    // Save old position for undo
    Math::Vector3d oldPos = transform->localPosition;
    Math::Quaterniond oldRot = transform->localRotation;
    Math::Vector3d oldScale = transform->localScale;
    
    // Set new position to center of children (in local space if has parent)
    if (transform->parent) {
        // Convert world center to local space
        Math::Matrix4d worldToLocal = transform->parent->GetWorldToLocalMatrix();
        Math::Vector3d localCenter = worldToLocal.transformPoint(center);
        transform->localPosition = localCenter;
    } else {
        transform->localPosition = center;
    }
    transform->UpdateWorldTransform();
    
    // Create undo command
    Math::Vector3d newPos = transform->localPosition;
    auto command = std::make_unique<TransformUndoCommand>(
        entityId,
        oldPos, oldRot, oldScale,
        newPos, oldRot, oldScale
    );
    UndoSystem::GetInstance().ExecuteCommand(std::move(command));
    
    Core::Log::InfoFmt("Centered GameObject on children");
}

// ========== Creation/Destruction API ==========

EntityID EditorAPI::CreateGameObject(const std::string& name) {
    if (!s_currentScene) {
        return 0;
    }
    
    GameObject* obj = s_currentScene->CreateGameObject(name);
    EntityID entityId = GameObjectToEntityId(obj);
    
    // Create undo command
    auto command = std::make_unique<CreateGameObjectUndoCommand>(entityId, name);
    UndoSystem::GetInstance().ExecuteCommand(std::move(command));
    
    return entityId;
}

void EditorAPI::DestroyGameObject(EntityID entityId) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (obj && s_currentScene) {
        // Create undo command before deletion
        auto command = std::make_unique<DeleteGameObjectUndoCommand>(entityId);
        UndoSystem::GetInstance().ExecuteCommand(std::move(command));
    }
}

EntityID EditorAPI::DuplicateGameObject(EntityID entityId) {
    GameObject* obj = EntityIdToGameObject(entityId);
    if (!obj || !s_currentScene) {
        return 0;
    }
    
    // Create a new GameObject with the same name + " (Clone)"
    std::string newName = obj->GetName() + " (Clone)";
    GameObject* duplicated = s_currentScene->CreateGameObject(newName);
    
    if (!duplicated) {
        return 0;
    }
    
    // Copy Transform
    Transform* srcTransform = obj->GetTransform();
    Transform* dstTransform = duplicated->GetTransform();
    if (srcTransform && dstTransform) {
        dstTransform->localPosition = srcTransform->localPosition;
        dstTransform->localRotation = srcTransform->localRotation;
        dstTransform->localScale = srcTransform->localScale;
        dstTransform->UpdateWorldTransform();
    }
    
    // Copy active state
    duplicated->SetActive(obj->IsActive());
    
    // Copy tag and layer
    duplicated->SetTag(obj->GetTag());
    duplicated->SetLayer(obj->GetLayer());
    
    // TODO: Copy other components
    
    return GameObjectToEntityId(duplicated);
}

} // namespace UI
} // namespace Engine
