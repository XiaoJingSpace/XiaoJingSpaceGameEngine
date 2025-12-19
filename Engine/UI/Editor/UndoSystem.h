#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <string>

namespace Engine {
namespace UI {

/**
 * @brief Undo Command Interface
 */
class IUndoCommand {
public:
    virtual ~IUndoCommand() = default;
    virtual void Execute() = 0;
    virtual void Undo() = 0;
    virtual std::string GetDescription() const = 0;
};

/**
 * @brief Undo System
 * 
 * Manages undo/redo operations using command pattern
 */
class UndoSystem {
public:
    static UndoSystem& GetInstance();
    
    /**
     * @brief Execute command and add to undo stack
     */
    void ExecuteCommand(std::unique_ptr<IUndoCommand> command);
    
    /**
     * @brief Undo last command
     */
    bool Undo();
    
    /**
     * @brief Redo last undone command
     */
    bool Redo();
    
    /**
     * @brief Clear undo/redo stacks
     */
    void Clear();
    
    /**
     * @brief Check if undo is available
     */
    bool CanUndo() const { return !undoStack_.empty(); }
    
    /**
     * @brief Check if redo is available
     */
    bool CanRedo() const { return !redoStack_.empty(); }
    
    /**
     * @brief Get undo description
     */
    std::string GetUndoDescription() const;
    
    /**
     * @brief Get redo description
     */
    std::string GetRedoDescription() const;
    
    /**
     * @brief Set max undo stack size
     */
    void SetMaxStackSize(size_t size) { maxStackSize_ = size; }

private:
    UndoSystem() = default;
    ~UndoSystem() = default;
    UndoSystem(const UndoSystem&) = delete;
    UndoSystem& operator=(const UndoSystem&) = delete;
    
    std::vector<std::unique_ptr<IUndoCommand>> undoStack_;
    std::vector<std::unique_ptr<IUndoCommand>> redoStack_;
    size_t maxStackSize_ = 100;
};

} // namespace UI
} // namespace Engine
