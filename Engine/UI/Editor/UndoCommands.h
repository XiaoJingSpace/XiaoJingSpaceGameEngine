#pragma once

#include "UndoSystem.h"
#include "EditorAPI.h"
#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include <string>
#include <memory>

namespace Engine {
namespace UI {

/**
 * @brief Transform Undo Command
 */
class TransformUndoCommand : public IUndoCommand {
public:
    TransformUndoCommand(EntityID entityId, 
                         const Math::Vector3d& oldPos, const Math::Quaterniond& oldRot, const Math::Vector3d& oldScale,
                         const Math::Vector3d& newPos, const Math::Quaterniond& newRot, const Math::Vector3d& newScale);
    
    void Execute() override;
    void Undo() override;
    std::string GetDescription() const override { return "Transform"; }

private:
    EntityID entityId_;
    Math::Vector3d oldPos_, newPos_;
    Math::Quaterniond oldRot_, newRot_;
    Math::Vector3d oldScale_, newScale_;
};

/**
 * @brief Create GameObject Undo Command
 */
class CreateGameObjectUndoCommand : public IUndoCommand {
public:
    CreateGameObjectUndoCommand(EntityID entityId, const std::string& name);
    
    void Execute() override;
    void Undo() override;
    std::string GetDescription() const override { return "Create " + name_; }

private:
    EntityID entityId_;
    std::string name_;
};

/**
 * @brief Delete GameObject Undo Command
 */
class DeleteGameObjectUndoCommand : public IUndoCommand {
public:
    DeleteGameObjectUndoCommand(EntityID entityId);
    
    void Execute() override;
    void Undo() override;
    std::string GetDescription() const override { return "Delete GameObject"; }

private:
    EntityID entityId_;
    std::unique_ptr<Core::GameObjectData> gameObjectData_;
    EntityID parentId_;
};

/**
 * @brief Set Parent Undo Command
 */
class SetParentUndoCommand : public IUndoCommand {
public:
    SetParentUndoCommand(EntityID childId, EntityID oldParentId, EntityID newParentId);
    
    void Execute() override;
    void Undo() override;
    std::string GetDescription() const override { return "Set Parent"; }

private:
    EntityID childId_;
    EntityID oldParentId_;
    EntityID newParentId_;
};

/**
 * @brief Set GameObject Name Undo Command
 */
class SetGameObjectNameUndoCommand : public IUndoCommand {
public:
    SetGameObjectNameUndoCommand(EntityID entityId, const std::string& oldName, const std::string& newName);
    
    void Execute() override;
    void Undo() override;
    std::string GetDescription() const override { return "Rename GameObject"; }

private:
    EntityID entityId_;
    std::string oldName_;
    std::string newName_;
};

/**
 * @brief Set GameObject Active Undo Command
 */
class SetGameObjectActiveUndoCommand : public IUndoCommand {
public:
    SetGameObjectActiveUndoCommand(EntityID entityId, bool oldActive, bool newActive);
    
    void Execute() override;
    void Undo() override;
    std::string GetDescription() const override { return "Set Active"; }

private:
    EntityID entityId_;
    bool oldActive_;
    bool newActive_;
};

/**
 * @brief Add Component Undo Command
 */
class AddComponentUndoCommand : public IUndoCommand {
public:
    AddComponentUndoCommand(EntityID entityId, const std::string& componentType, ComponentHandle componentHandle);
    
    void Execute() override;
    void Undo() override;
    std::string GetDescription() const override { return "Add " + componentType_; }

private:
    EntityID entityId_;
    std::string componentType_;
    ComponentHandle componentHandle_;
};

/**
 * @brief Remove Component Undo Command
 */
class RemoveComponentUndoCommand : public IUndoCommand {
public:
    RemoveComponentUndoCommand(EntityID entityId, const std::string& componentType, ComponentHandle componentHandle);
    
    void Execute() override;
    void Undo() override;
    std::string GetDescription() const override { return "Remove " + componentType_; }

private:
    EntityID entityId_;
    std::string componentType_;
    ComponentHandle componentHandle_;
    // Note: Component serialization would be needed for full undo support
    // For now, component is recreated without preserving data
};

} // namespace UI
} // namespace Engine
