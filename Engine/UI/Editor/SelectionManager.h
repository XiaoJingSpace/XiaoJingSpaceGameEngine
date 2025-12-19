#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <cstdint>
#include <memory>
#include <vector>
#include <functional>
#include <algorithm>

// Include Engine headers AFTER standard library
#include "EditorAPI.h"

namespace Engine {
namespace UI {

// Use EntityID from EditorAPI
using EntityID = EditorAPI::EntityID;

/**
 * @brief Selection Manager
 * 
 * Manages the currently selected GameObject for Hierarchy and Inspector panels.
 * This is a singleton that coordinates selection between UI panels.
 */
class SelectionManager {
public:
    static SelectionManager& GetInstance();
    
    /**
     * @brief Get currently selected GameObject ID (0 if none)
     * @deprecated Use GetSelectedObjects() for multi-select support
     */
    EntityID GetSelected() const { 
        return this->selectedObjects_.empty() ? 0 : this->selectedObjects_[0];
    }
    
    /**
     * @brief Get all selected objects
     */
    const ::std::vector<EntityID>& GetSelectedObjects() const { return selectedObjects_; }
    
    /**
     * @brief Set selected GameObject (single selection)
     */
    void SetSelected(EntityID entityId);
    
    /**
     * @brief Add object to selection (multi-select)
     */
    void AddToSelection(EntityID entityId);
    
    /**
     * @brief Remove object from selection
     */
    void RemoveFromSelection(EntityID entityId);
    
    /**
     * @brief Set multiple selected objects
     */
    void SetSelectedObjects(const ::std::vector<EntityID>& entityIds);
    
    /**
     * @brief Clear selection
     */
    void ClearSelection();
    
    /**
     * @brief Check if an entity is selected
     */
    bool IsSelected(EntityID entityId) const {
        return ::std::find(this->selectedObjects_.begin(), this->selectedObjects_.end(), entityId) != this->selectedObjects_.end();
    }
    
    /**
     * @brief Get selection count
     */
    size_t GetSelectionCount() const { return this->selectedObjects_.size(); }
    
    /**
     * @brief Check if multi-select is active
     */
    bool IsMultiSelect() const { return this->selectedObjects_.size() > 1; }
    
    /**
     * @brief Selection change callback
     */
    using SelectionChangedCallback = ::std::function<void(EntityID)>;
    
    /**
     * @brief Register callback for selection changes
     */
    void RegisterSelectionChangedCallback(SelectionChangedCallback callback);
    
private:
    SelectionManager() = default;
    ~SelectionManager() = default;
    SelectionManager(const SelectionManager&) = delete;
    SelectionManager& operator=(const SelectionManager&) = delete;
    
    ::std::vector<EntityID> selectedObjects_;  // Multi-select support
    ::std::vector<SelectionChangedCallback> callbacks_;
    
    void NotifySelectionChanged();
};

} // namespace UI
} // namespace Engine
