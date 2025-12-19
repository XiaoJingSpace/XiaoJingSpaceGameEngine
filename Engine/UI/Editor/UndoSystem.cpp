#include "UndoSystem.h"
#include <algorithm>

namespace Engine {
namespace UI {

UndoSystem& UndoSystem::GetInstance() {
    static UndoSystem instance;
    return instance;
}

void UndoSystem::ExecuteCommand(std::unique_ptr<IUndoCommand> command) {
    if (!command) {
        return;
    }
    
    // Execute command
    command->Execute();
    
    // Add to undo stack
    undoStack_.push_back(std::move(command));
    
    // Limit stack size
    if (undoStack_.size() > maxStackSize_) {
        undoStack_.erase(undoStack_.begin());
    }
    
    // Clear redo stack when new command is executed
    redoStack_.clear();
}

bool UndoSystem::Undo() {
    if (undoStack_.empty()) {
        return false;
    }
    
    auto command = std::move(undoStack_.back());
    undoStack_.pop_back();
    
    command->Undo();
    
    redoStack_.push_back(std::move(command));
    
    // Limit redo stack size
    if (redoStack_.size() > maxStackSize_) {
        redoStack_.erase(redoStack_.begin());
    }
    
    return true;
}

bool UndoSystem::Redo() {
    if (redoStack_.empty()) {
        return false;
    }
    
    auto command = std::move(redoStack_.back());
    redoStack_.pop_back();
    
    command->Execute();
    
    undoStack_.push_back(std::move(command));
    
    // Limit undo stack size
    if (undoStack_.size() > maxStackSize_) {
        undoStack_.erase(undoStack_.begin());
    }
    
    return true;
}

void UndoSystem::Clear() {
    undoStack_.clear();
    redoStack_.clear();
}

std::string UndoSystem::GetUndoDescription() const {
    if (undoStack_.empty()) {
        return "";
    }
    return undoStack_.back()->GetDescription();
}

std::string UndoSystem::GetRedoDescription() const {
    if (redoStack_.empty()) {
        return "";
    }
    return redoStack_.back()->GetDescription();
}

} // namespace UI
} // namespace Engine
