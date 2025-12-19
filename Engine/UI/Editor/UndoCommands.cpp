#include "UndoCommands.h"
#include "EditorAPI.h"
#include "SelectionManager.h"
#include "../../Core/GameObject/GameObjectSerializer.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/GameObject/GameObjectData.h"
#include "../../Core/Transform/Transform.h"
#include "../../Core/Math/Quaterniond.h"
#include "../../Application/Application.h"
#include "../../Core/Scene/Scene.h"

namespace Engine {
namespace UI {

// TransformUndoCommand
TransformUndoCommand::TransformUndoCommand(EntityID entityId,
                                           const Math::Vector3d& oldPos, const Math::Quaterniond& oldRot, const Math::Vector3d& oldScale,
                                           const Math::Vector3d& newPos, const Math::Quaterniond& newRot, const Math::Vector3d& newScale)
    : entityId_(entityId)
    , oldPos_(oldPos), newPos_(newPos)
    , oldRot_(oldRot), newRot_(newRot)
    , oldScale_(oldScale), newScale_(newScale)
{
}

void TransformUndoCommand::Execute() {
    EditorAPI::SetTransformPosition(entityId_, newPos_.x, newPos_.y, newPos_.z);
    
    Math::Vector3d euler = newRot_.eulerAngles();
    EditorAPI::SetTransformRotation(entityId_, euler.x, euler.y, euler.z);
    
    EditorAPI::SetTransformScale(entityId_, newScale_.x, newScale_.y, newScale_.z);
}

void TransformUndoCommand::Undo() {
    EditorAPI::SetTransformPosition(entityId_, oldPos_.x, oldPos_.y, oldPos_.z);
    
    Math::Vector3d euler = oldRot_.eulerAngles();
    EditorAPI::SetTransformRotation(entityId_, euler.x, euler.y, euler.z);
    
    EditorAPI::SetTransformScale(entityId_, oldScale_.x, oldScale_.y, oldScale_.z);
}

// CreateGameObjectUndoCommand
CreateGameObjectUndoCommand::CreateGameObjectUndoCommand(EntityID entityId, const std::string& name)
    : entityId_(entityId), name_(name)
{
}

void CreateGameObjectUndoCommand::Execute() {
    // GameObject already created, just select it
    SelectionManager::GetInstance().SetSelected(entityId_);
}

void CreateGameObjectUndoCommand::Undo() {
    EditorAPI::DestroyGameObject(entityId_);
    SelectionManager::GetInstance().ClearSelection();
}

// DeleteGameObjectUndoCommand
DeleteGameObjectUndoCommand::DeleteGameObjectUndoCommand(EntityID entityId)
    : entityId_(entityId)
{
    // Serialize GameObject before deletion
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (gameObject) {
        gameObjectData_ = Core::GameObjectSerializer::Serialize(gameObject);
        
        // Store parent ID
        auto* parent = gameObject->GetParent();
        parentId_ = parent ? static_cast<EntityID>(parent->GetEntity()) : 0;
    }
}

void DeleteGameObjectUndoCommand::Execute() {
    // Actually delete the GameObject
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId_);
    if (gameObject) {
        auto* scene = Application::Get().GetScene();
        if (scene) {
            scene->DestroyGameObject(gameObject);
        }
    }
    SelectionManager::GetInstance().ClearSelection();
}

void DeleteGameObjectUndoCommand::Undo() {
    if (!gameObjectData_) {
        return;
    }
    
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return;
    }
    
    // Restore GameObject
    Core::GameObject* parent = nullptr;
    if (parentId_ != 0) {
        parent = reinterpret_cast<Core::GameObject*>(parentId_);
    }
    
    Core::GameObject* restored = gameObjectData_->CreateGameObject(scene, parent);
    if (restored) {
        entityId_ = static_cast<EntityID>(restored->GetEntity());
        SelectionManager::GetInstance().SetSelected(entityId_);
    }
}

// SetParentUndoCommand
SetParentUndoCommand::SetParentUndoCommand(EntityID childId, EntityID oldParentId, EntityID newParentId)
    : childId_(childId), oldParentId_(oldParentId), newParentId_(newParentId)
{
}

void SetParentUndoCommand::Execute() {
    if (newParentId_ == 0) {
        EditorAPI::RemoveParent(childId_);
    } else {
        EditorAPI::SetParent(childId_, newParentId_);
    }
}

void SetParentUndoCommand::Undo() {
    if (oldParentId_ == 0) {
        EditorAPI::RemoveParent(childId_);
    } else {
        EditorAPI::SetParent(childId_, oldParentId_);
    }
}

// SetGameObjectNameUndoCommand
SetGameObjectNameUndoCommand::SetGameObjectNameUndoCommand(EntityID entityId, const std::string& oldName, const std::string& newName)
    : entityId_(entityId), oldName_(oldName), newName_(newName)
{
}

void SetGameObjectNameUndoCommand::Execute() {
    EditorAPI::SetGameObjectName(entityId_, newName_);
}

void SetGameObjectNameUndoCommand::Undo() {
    EditorAPI::SetGameObjectName(entityId_, oldName_);
}

// SetGameObjectActiveUndoCommand
SetGameObjectActiveUndoCommand::SetGameObjectActiveUndoCommand(EntityID entityId, bool oldActive, bool newActive)
    : entityId_(entityId), oldActive_(oldActive), newActive_(newActive)
{
}

void SetGameObjectActiveUndoCommand::Execute() {
    EditorAPI::SetGameObjectActive(entityId_, newActive_);
}

void SetGameObjectActiveUndoCommand::Undo() {
    EditorAPI::SetGameObjectActive(entityId_, oldActive_);
}

// AddComponentUndoCommand
AddComponentUndoCommand::AddComponentUndoCommand(EntityID entityId, const std::string& componentType, ComponentHandle componentHandle)
    : entityId_(entityId), componentType_(componentType), componentHandle_(componentHandle)
{
}

void AddComponentUndoCommand::Execute() {
    // Component already added, nothing to do
}

void AddComponentUndoCommand::Undo() {
    EditorAPI::RemoveComponent(entityId_, componentHandle_);
}

// RemoveComponentUndoCommand
RemoveComponentUndoCommand::RemoveComponentUndoCommand(EntityID entityId, const std::string& componentType, ComponentHandle componentHandle)
    : entityId_(entityId), componentType_(componentType), componentHandle_(componentHandle)
{
    // Note: Component serialization would be needed for full undo support
    // For now, we just store the component type and handle
}

void RemoveComponentUndoCommand::Execute() {
    EditorAPI::RemoveComponent(entityId_, componentHandle_);
}

void RemoveComponentUndoCommand::Undo() {
    // Restore component (recreated without preserving data)
    ComponentHandle restoredHandle = EditorAPI::AddComponent(entityId_, componentType_);
    componentHandle_ = restoredHandle;
}

} // namespace UI
} // namespace Engine
