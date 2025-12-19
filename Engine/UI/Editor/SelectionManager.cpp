#include "SelectionManager.h"
#include <algorithm>

namespace Engine {
namespace UI {

SelectionManager& SelectionManager::GetInstance() {
    static SelectionManager instance;
    return instance;
}

void SelectionManager::SetSelected(EntityID entityId) {
    // Single selection - clear and set new selection
    if (entityId == 0) {
        ClearSelection();
        return;
    }
    
    bool changed = false;
    if (selectedObjects_.size() != 1 || selectedObjects_[0] != entityId) {
        selectedObjects_.clear();
        selectedObjects_.push_back(entityId);
        changed = true;
    }
    
    if (changed) {
        NotifySelectionChanged();
    }
}

void SelectionManager::AddToSelection(EntityID entityId) {
    if (entityId == 0) {
        return;
    }
    
    auto it = std::find(selectedObjects_.begin(), selectedObjects_.end(), entityId);
    if (it == selectedObjects_.end()) {
        selectedObjects_.push_back(entityId);
        NotifySelectionChanged();
    }
}

void SelectionManager::RemoveFromSelection(EntityID entityId) {
    auto it = std::find(selectedObjects_.begin(), selectedObjects_.end(), entityId);
    if (it != selectedObjects_.end()) {
        selectedObjects_.erase(it);
        NotifySelectionChanged();
    }
}

void SelectionManager::SetSelectedObjects(const std::vector<EntityID>& entityIds) {
    selectedObjects_ = entityIds;
    // Remove duplicates
    std::sort(selectedObjects_.begin(), selectedObjects_.end());
    selectedObjects_.erase(std::unique(selectedObjects_.begin(), selectedObjects_.end()), selectedObjects_.end());
    NotifySelectionChanged();
}

void SelectionManager::ClearSelection() {
    if (!selectedObjects_.empty()) {
        selectedObjects_.clear();
        NotifySelectionChanged();
    }
}

void SelectionManager::RegisterSelectionChangedCallback(SelectionChangedCallback callback) {
    callbacks_.push_back(callback);
}

void SelectionManager::NotifySelectionChanged() {
    // Notify with first selected object (for backward compatibility)
    EntityID firstSelected = selectedObjects_.empty() ? 0 : selectedObjects_[0];
    for (auto& callback : callbacks_) {
        if (callback) {
            callback(firstSelected);
        }
    }
}

} // namespace UI
} // namespace Engine
