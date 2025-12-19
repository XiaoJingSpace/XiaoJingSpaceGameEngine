#include "InspectorPanel.h"
#include "PropertyEditor.h"
#include "SerializedObject.h"
#include "EditorUtility.h"
#include "UndoCommands.h"
#include "UndoSystem.h"
#include "../../Asset/PrefabManager.h"
#include "../../Core/Prefab/PrefabConnection.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Component/Component.h"
#include "../../Core/Component/ComponentRegistry.h"
#include "../../Systems/Rendering/Camera.h"
#include "../../Systems/Rendering/Light.h"
#include "../../Systems/Rendering/MeshRenderer.h"
#include "../../Systems/Physics/Rigidbody.h"
#include "../../Systems/Physics/Collider.h"
#include "../../Core/Log.h"
#include "EditorAPI.h"

// ImGui includes
#include <imgui.h>
#include <imgui_internal.h>
#include "../../Core/Math/Quaterniond.h"
#include "../../Core/Math/Vector3d.h"
#include <string>
#include <algorithm>
#include <cmath>
#include <map>

namespace Engine {
namespace UI {

InspectorPanel::InspectorPanel() {
    displayedEntityId_ = 0;
}

void InspectorPanel::Render() {
    // Create the window
    ImGui::Begin(title_.c_str());
    
    // Render toolbar (lock, debug mode)
    RenderInspectorToolbar();
    
    ImGui::Separator();
    
    // Get currently selected GameObject (or locked GameObject)
    EntityID selectedId = isLocked_ ? lockedEntityId_ : SelectionManager::GetInstance().GetSelected();
    
    if (selectedId == 0) {
        // No selection
        ImGui::Text("No GameObject selected");
        ImGui::Text("Select a GameObject in the Hierarchy");
        displayedEntityId_ = 0;
    } else {
        // Render GameObject info
        RenderGameObjectHeader(selectedId);
        
        ImGui::Separator();
        
        // Render Transform component (always present)
        RenderTransformComponent(selectedId);
        
        ImGui::Separator();
        
        // Render other components
        auto components = EditorAPI::GetGameObjectComponents(selectedId);
        
        // Store component order for reordering
        std::map<int, EditorAPI::ComponentInfo> componentOrder;
        int index = 0;
        for (const auto& comp : components) {
            if (comp.typeName != "Transform") {
                componentOrder[index++] = comp;
            }
        }
        
        // Filter out Transform (already rendered) and render in order
        for (const auto& pair : componentOrder) {
            RenderComponent(pair.second, selectedId);
            ImGui::Separator();
        }
        
        // Handle component reordering
        if (draggedComponentIndex_ >= 0 && targetComponentIndex_ >= 0 && 
            draggedComponentIndex_ != targetComponentIndex_) {
            ReorderComponent(selectedId, draggedComponentIndex_, targetComponentIndex_);
            draggedComponentIndex_ = -1;
            targetComponentIndex_ = -1;
        }
        
        // Render Add Component button
        RenderAddComponentButton(selectedId);
        
        // Process component removals
        for (const auto& handle : componentsToRemove_) {
            // Get component info before removal
            auto componentInfo = EditorAPI::GetComponentInfo(selectedId, handle);
            if (componentInfo.isValid) {
                // Create undo command
                auto command = std::make_unique<RemoveComponentUndoCommand>(
                    selectedId, componentInfo.typeName, handle);
                UndoSystem::GetInstance().ExecuteCommand(std::move(command));
            } else {
                // Fallback: just remove without undo
                EditorAPI::RemoveComponent(selectedId, handle);
            }
        }
        componentsToRemove_.clear();
    }
    
    displayedEntityId_ = selectedId;
    
    ImGui::End();
}

void InspectorPanel::RenderGameObjectHeader(EntityID entityId) {
    auto info = EditorAPI::GetGameObjectInfo(entityId);
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    
    // Prefab header (if this is a prefab instance)
    bool isPrefabInstance = Asset::PrefabManager::GetInstance().IsPrefabInstance(gameObject);
    if (isPrefabInstance) {
        auto* connection = Asset::PrefabManager::GetInstance().GetConnection(gameObject);
        if (connection) {
            auto prefab = connection->GetPrefab();
            if (prefab) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.2f, 1.0f));
                ImGui::Text("📦 Prefab: %s", prefab->GetName().c_str());
                ImGui::PopStyleColor();
                
                // Prefab buttons
                ImGui::SameLine();
                if (ImGui::Button("Open")) {
                    // Open prefab asset in Inspector (select prefab asset)
                    // For now, just log - full implementation would require asset selection system
                    Core::Log::InfoFmt("Opening prefab: %s", prefab->GetName().c_str());
                }
                ImGui::SameLine();
                
                bool hasOverrides = connection->HasOverrides();
                if (hasOverrides) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.7f, 0.2f, 1.0f));
                    if (ImGui::Button("Apply")) {
                        connection->Apply();
                    }
                    ImGui::PopStyleColor();
                    ImGui::SameLine();
                    
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.2f, 0.2f, 1.0f));
                    if (ImGui::Button("Revert")) {
                        connection->Revert();
                    }
                    ImGui::PopStyleColor();
                }
                
                ImGui::Separator();
            }
        }
    }
    
    // Active checkbox
    bool active = info.active;
    if (ImGui::Checkbox("##Active", &active)) {
        auto command = std::make_unique<SetGameObjectActiveUndoCommand>(entityId, info.active, active);
        UndoSystem::GetInstance().ExecuteCommand(std::move(command));
    }
    ImGui::SameLine();
    
    // GameObject name (editable)
    std::string name = info.name;
    char nameBuffer[256];
    strncpy(nameBuffer, name.c_str(), sizeof(nameBuffer) - 1);
    nameBuffer[sizeof(nameBuffer) - 1] = '\0';
    
    ImGui::PushItemWidth(-1);
    static std::unordered_map<EntityID, std::string> lastEditedNames;
    static std::unordered_map<EntityID, bool> wasEditing;
    
    bool isEditing = ImGui::IsItemActive();
    bool wasEditingThis = wasEditing[entityId];
    wasEditing[entityId] = isEditing;
    
    bool nameChanged = ImGui::InputText("##Name", nameBuffer, sizeof(nameBuffer));
    
    if (nameChanged) {
        EditorAPI::SetGameObjectName(entityId, std::string(nameBuffer));
        lastEditedNames[entityId] = std::string(nameBuffer);
    }
    
    // Create undo command when editing finishes
    if (wasEditingThis && !isEditing && nameChanged && lastEditedNames.find(entityId) != lastEditedNames.end()) {
        auto command = std::make_unique<SetGameObjectNameUndoCommand>(entityId, info.name, lastEditedNames[entityId]);
        UndoSystem::GetInstance().ExecuteCommand(std::move(command));
        lastEditedNames.erase(entityId);
    }
    
    ImGui::PopItemWidth();
    
    // Tag and Layer (placeholder for future)
    ImGui::Text("Tag: Untagged");
    ImGui::SameLine();
    ImGui::Text("Layer: Default");
}

void InspectorPanel::RenderTransformComponent(EntityID entityId) {
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    bool isPrefabInstance = Asset::PrefabManager::GetInstance().IsPrefabInstance(gameObject);
    auto* connection = isPrefabInstance ? Asset::PrefabManager::GetInstance().GetConnection(gameObject) : nullptr;
    
    // Component header
    bool open = ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen);
    
    if (!open) {
        return;
    }
    
    // Get Transform data
    auto transformInfo = EditorAPI::GetTransformInfo(entityId);
    
    // Get or initialize last transform state
    TransformState& lastState = lastTransformState_[entityId];
    bool isFirstEdit = (lastTransformState_.find(entityId) == lastTransformState_.end());
    
    if (isFirstEdit) {
        lastState.position = Math::Vector3d(transformInfo.position[0], transformInfo.position[1], transformInfo.position[2]);
        lastState.rotation = Math::Quaterniond(transformInfo.rotation[0], transformInfo.rotation[1], 
                                               transformInfo.rotation[2], transformInfo.rotation[3]);
        lastState.scale = Math::Vector3d(transformInfo.scale[0], transformInfo.scale[1], transformInfo.scale[2]);
    }
    
    // Position
    double position[3] = {
        transformInfo.position[0],
        transformInfo.position[1],
        transformInfo.position[2]
    };
    
    bool positionChanged = RenderVector3Property("Position", position);
    bool wasEditing = ImGui::IsItemActive();
    
    // Rotation (Euler angles)
    Math::Quaterniond quat(
        transformInfo.rotation[0],
        transformInfo.rotation[1],
        transformInfo.rotation[2],
        transformInfo.rotation[3]
    );
    Math::Vector3d euler = quat.eulerAngles();
    double rotation[3] = {euler.x, euler.y, euler.z};
    
    bool rotationChanged = RenderVector3Property("Rotation", rotation);
    wasEditing = wasEditing || ImGui::IsItemActive();
    
    // Scale
    double scale[3] = {
        transformInfo.scale[0],
        transformInfo.scale[1],
        transformInfo.scale[2]
    };
    
    bool scaleChanged = RenderVector3Property("Scale", scale, 0.01, 0.0, 100.0);
    wasEditing = wasEditing || ImGui::IsItemActive();
    
    // Check if editing finished (mouse released)
    bool editingFinished = !wasEditing && (positionChanged || rotationChanged || scaleChanged);
    
    if (positionChanged || rotationChanged || scaleChanged) {
        // Update transform immediately
        if (positionChanged) {
            EditorAPI::SetTransformPosition(entityId, position[0], position[1], position[2]);
        }
        if (rotationChanged) {
            EditorAPI::SetTransformRotation(entityId, rotation[0], rotation[1], rotation[2]);
        }
        if (scaleChanged) {
            EditorAPI::SetTransformScale(entityId, scale[0], scale[1], scale[2]);
        }
    }
    
    // Create undo command when editing finishes
    if (editingFinished && (positionChanged || rotationChanged || scaleChanged)) {
        Math::Vector3d newPos(position[0], position[1], position[2]);
        Math::Quaterniond newRot = Math::Quaterniond::euler(euler.x * 3.14159 / 180.0, 
                                                             euler.y * 3.14159 / 180.0, 
                                                             euler.z * 3.14159 / 180.0);
        Math::Vector3d newScale(scale[0], scale[1], scale[2]);
        
        auto command = std::make_unique<TransformUndoCommand>(
            entityId,
            lastState.position, lastState.rotation, lastState.scale,
            newPos, newRot, newScale
        );
        UndoSystem::GetInstance().ExecuteCommand(std::move(command));
        
        // Update last state
        lastState.position = newPos;
        lastState.rotation = newRot;
        lastState.scale = newScale;
    }
    
    // Show override indicator if this is a prefab instance and position differs
    if (isPrefabInstance && connection && connection->HasOverrides()) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "*"); // Yellow asterisk for override
    }
}

void InspectorPanel::RenderComponent(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId) {
    // Skip rendering if component is disabled (but still show header)
    if (!componentInfo.enabled) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));  // Gray out disabled components
    }
    
    // Component header with remove button, enable/disable, context menu
    bool open = RenderComponentHeader(componentInfo, entityId);
    
    if (!componentInfo.enabled) {
        ImGui::PopStyleColor();
    }
    
    if (!open) {
        return;
    }
    
    // Only render properties if component is enabled
    if (componentInfo.enabled) {
        // Try to use SerializedObject for property editing
        auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
        Component* component = static_cast<Component*>(componentInfo.handle.ptr);
        
        if (gameObject && component) {
            // Create SerializedObject for the component
            SerializedObject serializedObject(component);
            
            // Render properties using SerializedObject
            // For now, fall back to PropertyEditor for component-specific rendering
            // In a full implementation, we'd render all properties from SerializedObject
            PropertyEditor::RenderComponentProperties(componentInfo, entityId);
            
            // Render debug mode properties if enabled
            if (debugMode_) {
                ImGui::Separator();
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Debug Properties");
                ImGui::Text("Component Handle: %p", componentInfo.handle.ptr);
                ImGui::Text("Component Type: %s", componentInfo.typeName.c_str());
                // In a full implementation, would show internal properties
            }
        } else {
            // Fallback to PropertyEditor
            PropertyEditor::RenderComponentProperties(componentInfo, entityId);
        }
    } else {
        ImGui::TextDisabled("Component is disabled");
    }
}

void InspectorPanel::RenderAddComponentButton(EntityID entityId) {
    if (ImGui::Button("Add Component", ImVec2(-1, 0))) {
        ImGui::OpenPopup("AddComponentMenu");
    }
    
    if (ImGui::BeginPopup("AddComponentMenu")) {
        // Get available component types
        auto componentTypes = EditorAPI::GetAvailableComponentTypes();
        
        // Filter out Transform (always present)
        for (const auto& typeName : componentTypes) {
            if (typeName == "Transform") {
                continue;
            }
            
            if (ImGui::MenuItem(typeName.c_str())) {
                ComponentHandle handle = EditorAPI::AddComponent(entityId, typeName);
                if (handle != 0) {
                    // Create undo command
                    auto command = std::make_unique<AddComponentUndoCommand>(entityId, typeName, handle);
                    UndoSystem::GetInstance().ExecuteCommand(std::move(command));
                }
            }
        }
        
        ImGui::EndPopup();
    }
}

bool InspectorPanel::RenderComponentHeader(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId) {
    ImGui::PushID(static_cast<int>(reinterpret_cast<intptr_t>(componentInfo.handle)));
    
    // Enable/Disable checkbox (before header)
    bool enabled = componentInfo.enabled;
    ImGui::Checkbox("##Enabled", &enabled);
    if (enabled != componentInfo.enabled) {
        EditorAPI::SetComponentEnabled(entityId, componentInfo.handle, enabled);
    }
    ImGui::SameLine();
    
    // Header with drag source for reordering
    ImGui::SetNextItemAllowOverlap();
    bool open = ImGui::CollapsingHeader(componentInfo.typeName.c_str(), 
                                        ImGuiTreeNodeFlags_AllowItemOverlap | 
                                        (componentInfo.enabled ? 0 : ImGuiTreeNodeFlags_DefaultOpen));
    
    // Drag source for component reordering
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
        ImGui::SetDragDropPayload("COMPONENT", &componentInfo.handle, sizeof(ComponentHandle));
        ImGui::Text("Reorder %s", componentInfo.typeName.c_str());
        ImGui::EndDragDropSource();
    }
    
    // Drop target for component reordering
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("COMPONENT")) {
            ComponentHandle draggedHandle = *static_cast<ComponentHandle*>(payload->Data);
            
            // Find indices of dragged and target components
            auto components = EditorAPI::GetGameObjectComponents(entityId);
            int draggedIndex = -1;
            int targetIndex = -1;
            
            for (size_t i = 0; i < components.size(); ++i) {
                if (components[i].handle.ptr == draggedHandle.ptr) {
                    draggedIndex = static_cast<int>(i);
                }
                if (components[i].handle.ptr == componentInfo.handle.ptr) {
                    targetIndex = static_cast<int>(i);
                }
            }
            
            if (draggedIndex >= 0 && targetIndex >= 0) {
                draggedComponentIndex_ = draggedIndex;
                targetComponentIndex_ = targetIndex;
            }
        }
        ImGui::EndDragDropTarget();
    }
    
    // Context menu button (three dots)
    ImGui::SameLine(ImGui::GetWindowWidth() - 60);
    if (ImGui::Button("...")) {
        ImGui::OpenPopup("ComponentContextMenu");
    }
    
    // Remove button (on the right side)
    ImGui::SameLine(ImGui::GetWindowWidth() - 30);
    if (ImGui::SmallButton("×")) {
        componentsToRemove_.push_back(componentInfo.handle);
    }
    
    // Context menu
    if (ImGui::BeginPopup("ComponentContextMenu")) {
        RenderComponentContextMenu(componentInfo, entityId);
        ImGui::EndPopup();
    }
    
    ImGui::PopID();
    
    return open;
}

void InspectorPanel::RenderComponentContextMenu(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId) {
    if (ImGui::MenuItem("Copy Component")) {
        CopyComponent(componentInfo, entityId);
    }
    
    if (ImGui::MenuItem("Paste Component Values", nullptr, false, componentClipboard_.isValid && 
                       componentClipboard_.componentType == componentInfo.typeName)) {
        PasteComponent(entityId, componentInfo.typeName);
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Reset")) {
        ResetComponent(componentInfo, entityId);
    }
    
    ImGui::Separator();
    
    if (ImGui::MenuItem("Remove Component")) {
        componentsToRemove_.push_back(componentInfo.handle);
    }
}

void InspectorPanel::CopyComponent(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId) {
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        return;
    }
    
    Component* component = static_cast<Component*>(componentInfo.handle.ptr);
    if (!component) {
        return;
    }
    
    // Serialize component using PropertyEditor
    componentClipboard_.componentType = componentInfo.typeName;
    componentClipboard_.componentData = PropertyEditor::SerializeComponent(component);
    componentClipboard_.isValid = !componentClipboard_.componentData.empty();
    
    if (componentClipboard_.isValid) {
        Core::Log::InfoFmt("Copied component '%s'", componentInfo.typeName.c_str());
    }
}

void InspectorPanel::PasteComponent(EntityID entityId, const std::string& componentType) {
    if (!componentClipboard_.isValid || componentClipboard_.componentType != componentType) {
        return;
    }
    
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        return;
    }
    
    // Deserialize component using PropertyEditor
    Component* component = PropertyEditor::DeserializeComponent(gameObject, componentType, componentClipboard_.componentData);
    
    if (component) {
        // Mark GameObject as dirty
        EditorUtility::SetDirty(gameObject);
        Core::Log::InfoFmt("Pasted component '%s'", componentType.c_str());
    } else {
        Core::Log::WarningFmt("Failed to paste component '%s'", componentType.c_str());
    }
}

void InspectorPanel::ResetComponent(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId) {
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        return;
    }
    
    Component* component = static_cast<Component*>(componentInfo.handle.ptr);
    if (!component) {
        return;
    }
    
    // Reset component based on type
    const std::string& typeName = componentInfo.typeName;
    
    if (typeName == "Camera") {
        auto* camera = dynamic_cast<Systems::Rendering::Camera*>(component);
        if (camera) {
            camera->SetFieldOfView(60.0f);
            camera->SetNearPlane(0.3f);
            camera->SetFarPlane(1000.0f);
            camera->SetProjectionType(Systems::Rendering::Camera::ProjectionType::Perspective);
            camera->SetDepth(0);
        }
    } else if (typeName == "Light") {
        auto* light = dynamic_cast<Systems::Rendering::Light*>(component);
        if (light) {
            light->SetType(Systems::Rendering::Light::LightType::Directional);
            light->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
            light->SetIntensity(1.0f);
            light->SetRange(10.0f);
            light->SetSpotAngle(30.0f);
            light->SetShadows(false);
        }
    } else if (typeName == "Rigidbody") {
        auto* rigidbody = dynamic_cast<Systems::Physics::Rigidbody*>(component);
        if (rigidbody) {
            rigidbody->SetMass(1.0);
            rigidbody->SetUseGravity(true);
            rigidbody->SetIsKinematic(false);
        }
    } else if (typeName.find("Collider") != std::string::npos) {
        auto* collider = dynamic_cast<Systems::Physics::Collider*>(component);
        if (collider) {
            collider->SetIsTrigger(false);
            collider->SetEnabled(true);
            collider->SetCenter(Math::Vector3d::zero);
        }
    }
    
    // Mark GameObject as dirty
    EditorUtility::SetDirty(gameObject);
    Core::Log::InfoFmt("Reset component '%s' to default values", typeName.c_str());
}

void InspectorPanel::ReorderComponent(EntityID entityId, int draggedIndex, int targetIndex) {
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        return;
    }
    
    // Get all components
    auto components = EditorAPI::GetGameObjectComponents(entityId);
    
    if (draggedIndex < 0 || draggedIndex >= static_cast<int>(components.size()) ||
        targetIndex < 0 || targetIndex >= static_cast<int>(components.size())) {
        return;
    }
    
    // Note: Component reordering in C++ requires access to internal component storage
    // For now, we'll log the reorder request
    // In a full implementation, we'd need EditorAPI::ReorderComponent or direct access to GameObject's component storage
    Core::Log::InfoFmt("Component reorder requested: %d -> %d", draggedIndex, targetIndex);
    
    // Mark GameObject as dirty
    EditorUtility::SetDirty(gameObject);
}

bool InspectorPanel::RenderDoubleProperty(const char* label, double* value, 
                                          double speed, double min, double max) {
    ImGui::PushID(label);
    
    ImGui::Text("%s", label);
    ImGui::SameLine();
    
    ImGui::PushItemWidth(-1);
    bool changed = ImGui::DragScalar("##Value", ImGuiDataType_Double, value, 
                                    static_cast<float>(speed), &min, &max, "%.3f");
    ImGui::PopItemWidth();
    
    ImGui::PopID();
    
    return changed;
}

bool InspectorPanel::RenderVector3Property(const char* label, double* values, 
                                           double speed, double min, double max) {
    ImGui::PushID(label);
    
    ImGui::Text("%s", label);
    
    // X, Y, Z labels
    const float labelWidth = 15.0f;
    const float inputWidth = (ImGui::GetContentRegionAvail().x - labelWidth * 3) / 3.0f;
    
    // X
    ImGui::PushItemWidth(labelWidth);
    ImGui::Text("X");
    ImGui::PopItemWidth();
    ImGui::SameLine();
    ImGui::PushItemWidth(inputWidth);
    bool changedX = ImGui::DragScalar("##X", ImGuiDataType_Double, &values[0], 
                                      static_cast<float>(speed), &min, &max, "%.3f");
    ImGui::PopItemWidth();
    
    // Y
    ImGui::SameLine();
    ImGui::PushItemWidth(labelWidth);
    ImGui::Text("Y");
    ImGui::PopItemWidth();
    ImGui::SameLine();
    ImGui::PushItemWidth(inputWidth);
    bool changedY = ImGui::DragScalar("##Y", ImGuiDataType_Double, &values[1], 
                                      static_cast<float>(speed), &min, &max, "%.3f");
    ImGui::PopItemWidth();
    
    // Z
    ImGui::SameLine();
    ImGui::PushItemWidth(labelWidth);
    ImGui::Text("Z");
    ImGui::PopItemWidth();
    ImGui::SameLine();
    ImGui::PushItemWidth(inputWidth);
    bool changedZ = ImGui::DragScalar("##Z", ImGuiDataType_Double, &values[2], 
                                      static_cast<float>(speed), &min, &max, "%.3f");
    ImGui::PopItemWidth();
    
    ImGui::PopID();
    
    return changedX || changedY || changedZ;
}

bool InspectorPanel::RenderStringProperty(const char* label, std::string& value) {
    ImGui::PushID(label);
    
    ImGui::Text("%s", label);
    ImGui::SameLine();
    
    char buffer[256];
    strncpy(buffer, value.c_str(), sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    
    ImGui::PushItemWidth(-1);
    bool changed = ImGui::InputText("##Value", buffer, sizeof(buffer));
    ImGui::PopItemWidth();
    
    if (changed) {
        value = std::string(buffer);
    }
    
    ImGui::PopID();
    
    return changed;
}

bool InspectorPanel::RenderBoolProperty(const char* label, bool& value) {
    ImGui::PushID(label);
    
    bool changed = ImGui::Checkbox(label, &value);
    
    ImGui::PopID();
    
    return changed;
}

void InspectorPanel::RenderInspectorToolbar() {
    // Lock button
    if (ImGui::Button(isLocked_ ? "Unlock" : "Lock")) {
        isLocked_ = !isLocked_;
        if (isLocked_) {
            lockedEntityId_ = SelectionManager::GetInstance().GetSelected();
        } else {
            lockedEntityId_ = 0;
        }
    }
    
    ImGui::SameLine();
    
    // Debug mode button
    if (ImGui::Button(debugMode_ ? "Debug: On" : "Debug: Off")) {
        debugMode_ = !debugMode_;
    }
}

} // namespace UI
} // namespace Engine
