#include "AnimatorWindow.h"
#include "../../../Systems/Animation/Animator.h"
#include "../../../Core/Component/Component.h"
#include "../../../Core/Component/ComponentRegistry.h"
#include "../../SelectionManager.h"
#include "../../EditorUtility.h"
#include <imgui.h>
#include <map>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

AnimatorWindow::AnimatorWindow() {
    SetTitle("Animator");
    SetSize(800, 600);
}

void AnimatorWindow::OnEnable() {
    currentAnimator_ = nullptr;
    selectedStateName_.clear();
    panX_ = 0.0f;
    panY_ = 0.0f;
    zoomLevel_ = 1.0f;
    statePositions_.clear();
}

void AnimatorWindow::OnDisable() {
    currentAnimator_ = nullptr;
}

void AnimatorWindow::OnGUI() {
    // Get selected GameObject's Animator component
    EntityID selectedId = SelectionManager::GetInstance().GetSelected();
    if (selectedId == 0) {
        ImGui::Text("No GameObject selected");
        ImGui::Text("Select a GameObject with an Animator component");
        return;
    }
    
    // Try to get Animator component
    // In a full implementation, would use proper component retrieval
    // For now, allow manual selection or use placeholder
    if (!currentAnimator_) {
        ImGui::Text("No Animator component found on selected GameObject");
        ImGui::Text("(Animator component access needs to be implemented)");
        // For demonstration, create a placeholder animator reference
        // In full implementation, would retrieve from GameObject
        return;
    }
    
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Main content area
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Parameters panel (left)
    ImGui::BeginChild("Parameters", ImVec2(200, contentSize.y), true);
    RenderParametersPanel();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // State machine view (center)
    ImGui::BeginChild("StateMachine", ImVec2(contentSize.x - 410, contentSize.y), true);
    RenderStateMachine();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Properties panel (right)
    ImGui::BeginChild("Properties", ImVec2(200, contentSize.y), true);
    RenderStateProperties();
    ImGui::EndChild();
}

void AnimatorWindow::RenderToolbar() {
    if (ImGui::Button("Create State")) {
        // Create new state dialog
        static char stateName[256] = "New State";
        if (ImGui::BeginPopupModal("CreateState", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::InputText("State Name", stateName, sizeof(stateName));
            if (ImGui::Button("Create")) {
                if (currentAnimator_ && strlen(stateName) > 0) {
                    currentAnimator_->AddState(stateName, nullptr);
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        if (ImGui::IsItemClicked()) {
            ImGui::OpenPopup("CreateState");
        }
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Create Transition")) {
        HandleTransitionCreation();
    }
    ImGui::SameLine();
    
    ImGui::Separator();
    ImGui::SameLine();
    
    // Zoom controls
    ImGui::Text("Zoom:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::DragFloat("##Zoom", &zoomLevel_, 0.1f, 0.1f, 5.0f);
    
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // Pan controls
    if (ImGui::Button("Reset View")) {
        panX_ = 0.0f;
        panY_ = 0.0f;
        zoomLevel_ = 1.0f;
    }
}

void AnimatorWindow::RenderParametersPanel() {
    if (!currentAnimator_) return;
    
    ImGui::Text("Parameters");
    ImGui::Separator();
    
    // Float parameters
    ImGui::Text("Float Parameters");
    if (ImGui::Button("+ Float")) {
        static char paramName[256] = "NewFloat";
        if (ImGui::BeginPopupModal("AddFloatParam", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::InputText("Parameter Name", paramName, sizeof(paramName));
            static float defaultValue = 0.0f;
            ImGui::DragFloat("Default Value", &defaultValue, 0.1f);
            if (ImGui::Button("Add")) {
                if (strlen(paramName) > 0) {
                    currentAnimator_->SetFloat(paramName, defaultValue);
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        if (ImGui::IsItemClicked()) {
            ImGui::OpenPopup("AddFloatParam");
        }
    }
    
    // Display float parameters using accessor
    const auto& floatParams = currentAnimator_->GetAllFloatParameters();
    for (const auto& [name, value] : floatParams) {
        ImGui::PushID(name.c_str());
        float paramValue = value;
        if (ImGui::DragFloat(name.c_str(), &paramValue, 0.1f)) {
            currentAnimator_->SetFloat(name, paramValue);
        }
        ImGui::SameLine();
        if (ImGui::Button("X")) {
            // Would remove parameter (need RemoveFloat method)
        }
        ImGui::PopID();
    }
    
    ImGui::Separator();
    
    // Bool parameters
    ImGui::Text("Bool Parameters");
    if (ImGui::Button("+ Bool")) {
        static char paramName[256] = "NewBool";
        if (ImGui::BeginPopupModal("AddBoolParam", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::InputText("Parameter Name", paramName, sizeof(paramName));
            static bool defaultValue = false;
            ImGui::Checkbox("Default Value", &defaultValue);
            if (ImGui::Button("Add")) {
                if (strlen(paramName) > 0) {
                    currentAnimator_->SetBool(paramName, defaultValue);
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        if (ImGui::IsItemClicked()) {
            ImGui::OpenPopup("AddBoolParam");
        }
    }
    
    // Display bool parameters using accessor
    const auto& boolParams = currentAnimator_->GetAllBoolParameters();
    for (const auto& [name, value] : boolParams) {
        ImGui::PushID(name.c_str());
        bool paramValue = value;
        if (ImGui::Checkbox(name.c_str(), &paramValue)) {
            currentAnimator_->SetBool(name, paramValue);
        }
        ImGui::SameLine();
        if (ImGui::Button("X")) {
            // Would remove parameter
        }
        ImGui::PopID();
    }
    
    ImGui::Separator();
    
    // Trigger parameters
    ImGui::Text("Trigger Parameters");
    if (ImGui::Button("+ Trigger")) {
        static char paramName[256] = "NewTrigger";
        if (ImGui::BeginPopupModal("AddTriggerParam", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::InputText("Parameter Name", paramName, sizeof(paramName));
            if (ImGui::Button("Add")) {
                if (strlen(paramName) > 0) {
                    currentAnimator_->SetTrigger(paramName);
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        if (ImGui::IsItemClicked()) {
            ImGui::OpenPopup("AddTriggerParam");
        }
    }
    
    // Display trigger parameters using accessor
    const auto& triggers = currentAnimator_->GetAllTriggers();
    for (const auto& [name, value] : triggers) {
        ImGui::PushID(name.c_str());
        ImGui::Text("%s", name.c_str());
        ImGui::SameLine();
        if (ImGui::Button("Fire")) {
            currentAnimator_->SetTrigger(name);
        }
        ImGui::SameLine();
        if (ImGui::Button("X")) {
            // Would remove trigger
        }
        ImGui::PopID();
    }
}

void AnimatorWindow::RenderStateMachine() {
    if (!currentAnimator_) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    // Draw background
    ImU32 bgColor = IM_COL32(40, 40, 40, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw grid
    float gridSize = 20.0f * zoomLevel_;
    ImU32 gridColor = IM_COL32(60, 60, 60, 255);
    
    for (float x = std::fmod(panX_, gridSize); x < canvasSize.x; x += gridSize) {
        drawList->AddLine(ImVec2(canvasPos.x + x, canvasPos.y), 
                         ImVec2(canvasPos.x + x, canvasPos.y + canvasSize.y), gridColor);
    }
    for (float y = std::fmod(panY_, gridSize); y < canvasSize.y; y += gridSize) {
        drawList->AddLine(ImVec2(canvasPos.x, canvasPos.y + y), 
                         ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + y), gridColor);
    }
    
    // Handle panning
    ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsWindowHovered() && ImGui::IsMouseDragging(2)) { // Middle mouse button
        panX_ += io.MouseDelta.x;
        panY_ += io.MouseDelta.y;
    }
    
    // Handle zoom
    if (ImGui::IsWindowHovered() && io.MouseWheel != 0.0f) {
        float zoomFactor = 1.0f + io.MouseWheel * 0.1f;
        zoomLevel_ *= zoomFactor;
        zoomLevel_ = std::clamp(zoomLevel_, 0.1f, 5.0f);
    }
    
    // Draw states and transitions using accessor methods
    const auto& allStates = currentAnimator_->GetAllStates();
    
    // Draw all transitions first (so they appear behind nodes)
    for (const auto& [stateName, state] : allStates) {
        for (const auto& transition : state.transitions) {
            ImVec2 fromPos = GetStatePosition(transition.fromState);
            ImVec2 toPos = GetStatePosition(transition.toState);
            DrawTransition(transition, fromPos, toPos);
        }
    }
    
    // Draw all state nodes
    for (const auto& [stateName, state] : allStates) {
        ImVec2 statePos = GetStatePosition(stateName);
        DrawStateNode(stateName, state, statePos);
    }
    
    // Handle state interaction (dragging, selection, etc.)
    HandleStateInteraction();
}

void AnimatorWindow::RenderLayersPanel() {
    // Animation layers panel
    // Placeholder
}

void AnimatorWindow::RenderStateProperties() {
    if (!currentAnimator_ || selectedStateName_.empty()) {
        ImGui::Text("No state selected");
        ImGui::Text("Click on a state node to select");
        return;
    }
    
    ImGui::Text("State Properties");
    ImGui::Separator();
    
    ImGui::Text("Name: %s", selectedStateName_.c_str());
    
    // Get state (would need accessor)
    Systems::Animation::AnimationState* state = currentAnimator_->GetState(selectedStateName_);
    if (!state) {
        ImGui::Text("State not found");
        return;
    }
    
    // State properties editing
    ImGui::Separator();
    
    // Speed
    float speed = state->speed;
    if (ImGui::DragFloat("Speed", &speed, 0.1f, 0.0f, 10.0f)) {
        state->speed = speed;
    }
    
    // Default state
    bool isDefault = state->isDefaultState;
    if (ImGui::Checkbox("Default State", &isDefault)) {
        if (isDefault) {
            currentAnimator_->SetDefaultState(selectedStateName_);
        }
    }
    
    ImGui::Separator();
    
    // Animation clip
    ImGui::Text("Animation Clip:");
    if (state->clip) {
        ImGui::Text("%s", state->clip->GetName().c_str());
    } else {
        ImGui::Text("(None)");
        if (ImGui::Button("Assign Clip...")) {
            // Would open asset picker
        }
    }
    
    ImGui::Separator();
    
    // Transitions
    ImGui::Text("Transitions (%zu)", state->transitions.size());
    static size_t selectedTransitionIndex = SIZE_MAX;
    
    for (size_t i = 0; i < state->transitions.size(); ++i) {
        const auto& transition = state->transitions[i];
        ImGui::PushID(static_cast<int>(i));
        
        bool isSelected = (selectedTransitionIndex == i);
        if (ImGui::Selectable(transition.toState.c_str(), isSelected)) {
            selectedTransitionIndex = i;
        }
        
        // Right-click to delete
        if (ImGui::BeginPopupContextItem()) {
            if (ImGui::MenuItem("Delete Transition")) {
                // Remove transition (would need RemoveTransition method)
                selectedTransitionIndex = SIZE_MAX;
            }
            ImGui::EndPopup();
        }
        
        ImGui::PopID();
    }
    
    // Edit selected transition
    if (selectedTransitionIndex < state->transitions.size()) {
        auto& transition = state->transitions[selectedTransitionIndex];
        ImGui::Separator();
        ImGui::Text("Transition: %s -> %s", transition.fromState.c_str(), transition.toState.c_str());
        
        // Edit transition properties
        if (ImGui::DragFloat("Duration", &transition.duration, 0.01f, 0.0f, 10.0f)) {
            // Duration updated
        }
        
        if (ImGui::Checkbox("Has Exit Time", &transition.hasExitTime)) {
            // Exit time flag updated
        }
        
        if (transition.hasExitTime) {
            if (ImGui::DragFloat("Exit Time", &transition.exitTime, 0.01f, 0.0f, 1.0f)) {
                // Exit time updated
            }
        }
        
        // Edit transition conditions
        ImGui::Separator();
        ImGui::Text("Conditions (%zu)", transition.conditions.size());
        
        for (size_t i = 0; i < transition.conditions.size(); ++i) {
            auto& condition = transition.conditions[i];
            ImGui::PushID(static_cast<int>(i));
            
            ImGui::Text("Condition %zu:", i + 1);
            
            // Parameter name
            static char paramName[256] = "";
            strncpy(paramName, condition.parameterName.c_str(), sizeof(paramName) - 1);
            if (ImGui::InputText("Parameter", paramName, sizeof(paramName))) {
                condition.parameterName = paramName;
            }
            
            // Condition type
            const char* typeNames[] = { "Float", "Bool", "Trigger" };
            int currentType = static_cast<int>(condition.type);
            if (ImGui::Combo("Type", &currentType, typeNames, 3)) {
                condition.type = static_cast<Systems::Animation::TransitionCondition::ConditionType>(currentType);
            }
            
            // Condition value based on type
            if (condition.type == Systems::Animation::TransitionCondition::ConditionType::Float) {
                const char* compareNames[] = { "Greater", "Less", "Equals", "NotEquals" };
                int compareMode = static_cast<int>(condition.compareMode);
                if (ImGui::Combo("Compare", &compareMode, compareNames, 4)) {
                    condition.compareMode = static_cast<Systems::Animation::TransitionCondition::CompareMode>(compareMode);
                }
                ImGui::DragFloat("Value", &condition.floatValue, 0.01f);
            } else if (condition.type == Systems::Animation::TransitionCondition::ConditionType::Bool) {
                ImGui::Checkbox("Value", &condition.boolValue);
            }
            
            if (ImGui::Button("Remove")) {
                transition.conditions.erase(transition.conditions.begin() + i);
                ImGui::PopID();
                break;
            }
            
            ImGui::PopID();
            ImGui::Separator();
        }
        
        if (ImGui::Button("Add Condition")) {
            Systems::Animation::TransitionCondition newCondition;
            newCondition.type = Systems::Animation::TransitionCondition::ConditionType::Bool;
            newCondition.parameterName = "NewParameter";
            transition.conditions.push_back(newCondition);
        }
    }
    
    if (ImGui::Button("Add Transition")) {
        HandleTransitionCreation();
    }
}

void AnimatorWindow::DrawStateNode(const std::string& stateName, const Systems::Animation::AnimationState& state, 
                                   const ImVec2& position) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    
    ImVec2 nodeSize(150, 80);
    ImVec2 nodePos(canvasPos.x + position.x + panX_, canvasPos.y + position.y + panY_);
    
    bool isSelected = (selectedStateName_ == stateName);
    bool isDefault = state.isDefaultState;
    
    ImU32 bgColor = isSelected ? IM_COL32(100, 150, 200, 255) : IM_COL32(60, 60, 60, 255);
    ImU32 borderColor = isDefault ? IM_COL32(255, 200, 0, 255) : IM_COL32(150, 150, 150, 255);
    
    // Draw node background with rounded corners
    drawList->AddRectFilled(nodePos, ImVec2(nodePos.x + nodeSize.x, nodePos.y + nodeSize.y), bgColor, 5.0f);
    drawList->AddRect(nodePos, ImVec2(nodePos.x + nodeSize.x, nodePos.y + nodeSize.y), borderColor, 5.0f, 0, 2.0f);
    
    // Draw state name
    ImVec2 textPos(nodePos.x + 10, nodePos.y + 10);
    drawList->AddText(textPos, IM_COL32(255, 255, 255, 255), stateName.c_str());
    
    // Draw clip name if available
    if (state.clip) {
        ImVec2 clipTextPos(nodePos.x + 10, nodePos.y + 30);
        drawList->AddText(clipTextPos, IM_COL32(200, 200, 200, 255), state.clip->GetName().c_str());
    }
    
    // Check for mouse click
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mousePos = io.MousePos;
    
    if (mousePos.x >= nodePos.x && mousePos.x <= nodePos.x + nodeSize.x &&
        mousePos.y >= nodePos.y && mousePos.y <= nodePos.y + nodeSize.y) {
        if (io.MouseClicked[0]) {
            selectedStateName_ = stateName;
        }
        
        // Right click context menu
        if (io.MouseClicked[1]) {
            ImGui::OpenPopup(("StateContext_" + stateName).c_str());
        }
    }
    
    // Context menu
    if (ImGui::BeginPopup(("StateContext_" + stateName).c_str())) {
        if (ImGui::MenuItem("Set as Default")) {
            if (currentAnimator_) {
                currentAnimator_->SetDefaultState(stateName);
            }
        }
        if (ImGui::MenuItem("Delete State")) {
            // Would need delete method
        }
        ImGui::EndPopup();
    }
}

void AnimatorWindow::DrawTransition(const Systems::Animation::StateTransition& transition,
                                    const ImVec2& fromPos, const ImVec2& toPos) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    
    ImVec2 fromScreen(canvasPos.x + fromPos.x + panX_, canvasPos.y + fromPos.y + panY_);
    ImVec2 toScreen(canvasPos.x + toPos.x + panX_, canvasPos.y + toPos.y + panY_);
    
    // Offset to connect to node edges
    ImVec2 dir(toScreen.x - fromScreen.x, toScreen.y - fromScreen.y);
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len > 0.0f) {
        dir.x /= len;
        dir.y /= len;
        
        // Adjust start/end points to node edges
        fromScreen = ImVec2(fromScreen.x + dir.x * 75.0f, fromScreen.y + dir.y * 40.0f);
        toScreen = ImVec2(toScreen.x - dir.x * 75.0f, toScreen.y - dir.y * 40.0f);
    }
    
    // Draw arrow line
    ImU32 lineColor = IM_COL32(200, 200, 200, 255);
    drawList->AddLine(fromScreen, toScreen, lineColor, 2.0f);
    
    // Draw arrow head
    if (len > 0.0f) {
        ImVec2 arrowHead = ImVec2(toScreen.x - dir.x * 10, toScreen.y - dir.y * 10);
        ImVec2 perp(-dir.y, dir.x);
        
        ImVec2 p1 = ImVec2(arrowHead.x - dir.x * 8 + perp.x * 5, arrowHead.y - dir.y * 8 + perp.y * 5);
        ImVec2 p2 = ImVec2(arrowHead.x - dir.x * 8 - perp.x * 5, arrowHead.y - dir.y * 8 - perp.y * 5);
        drawList->AddTriangleFilled(p1, p2, arrowHead, lineColor);
    }
    
    // Draw transition label (duration)
    if (len > 50.0f) {
        ImVec2 labelPos((fromScreen.x + toScreen.x) * 0.5f, (fromScreen.y + toScreen.y) * 0.5f);
        char label[32];
        snprintf(label, sizeof(label), "%.2fs", transition.duration);
        drawList->AddText(labelPos, IM_COL32(255, 255, 255, 255), label);
    }
}

// Static variables for interaction state
static bool s_isDraggingState = false;
static std::string s_draggingStateName;
static ImVec2 s_dragStartMousePos;
static ImVec2 s_dragStartStatePos;

static bool s_isCreatingTransition = false;
static std::string s_transitionFromState;
static ImVec2 s_transitionStartPos;

void AnimatorWindow::HandleStateInteraction() {
    if (!currentAnimator_) return;
    
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mousePos = io.MousePos;
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    
    const auto& allStates = currentAnimator_->GetAllStates();
    
    // Handle state node dragging
    if (s_isDraggingState && io.MouseDown[0]) {
        ImVec2 mouseDelta(mousePos.x - s_dragStartMousePos.x, mousePos.y - s_dragStartMousePos.y);
        ImVec2 newPos(s_dragStartStatePos.x + mouseDelta.x, s_dragStartStatePos.y + mouseDelta.y);
        SetStatePosition(s_draggingStateName, newPos);
    } else {
        s_isDraggingState = false;
    }
    
    // Check for state node clicks and start dragging
    for (const auto& [stateName, state] : allStates) {
        ImVec2 statePos = GetStatePosition(stateName);
        ImVec2 nodePos(canvasPos.x + statePos.x + panX_, canvasPos.y + statePos.y + panY_);
        ImVec2 nodeSize(150, 80);
        
        // Check if mouse is over state node
        bool isHovered = mousePos.x >= nodePos.x && mousePos.x <= nodePos.x + nodeSize.x &&
                         mousePos.y >= nodePos.y && mousePos.y <= nodePos.y + nodeSize.y;
        
        if (isHovered) {
            // Select state on click
            if (io.MouseClicked[0]) {
                selectedStateName_ = stateName;
                // Start dragging
                s_isDraggingState = true;
                s_draggingStateName = stateName;
                s_dragStartMousePos = mousePos;
                s_dragStartStatePos = statePos;
            }
        }
    }
    
    // Handle transition creation (right-click drag from state to state)
    if (io.MouseClicked[1]) { // Right mouse button
        // Check if clicking on a state
        for (const auto& [stateName, state] : allStates) {
            ImVec2 statePos = GetStatePosition(stateName);
            ImVec2 nodePos(canvasPos.x + statePos.x + panX_, canvasPos.y + statePos.y + panY_);
            ImVec2 nodeSize(150, 80);
            
            if (mousePos.x >= nodePos.x && mousePos.x <= nodePos.x + nodeSize.x &&
                mousePos.y >= nodePos.y && mousePos.y <= nodePos.y + nodeSize.y) {
                s_isCreatingTransition = true;
                s_transitionFromState = stateName;
                s_transitionStartPos = mousePos;
                break;
            }
        }
    }
    
    // Draw transition preview while dragging
    if (s_isCreatingTransition && io.MouseDown[1]) {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        ImVec2 fromStatePos = GetStatePosition(s_transitionFromState);
        ImVec2 fromPos(canvasPos.x + fromStatePos.x + panX_ + 75, canvasPos.y + fromStatePos.y + panY_ + 40);
        drawList->AddLine(fromPos, mousePos, IM_COL32(200, 200, 200, 255), 2.0f);
    }
    
    // Complete transition creation
    if (s_isCreatingTransition && io.MouseReleased[1]) {
        // Check if releasing on a state
        for (const auto& [stateName, state] : allStates) {
            if (stateName == s_transitionFromState) continue;
            
            ImVec2 statePos = GetStatePosition(stateName);
            ImVec2 nodePos(canvasPos.x + statePos.x + panX_, canvasPos.y + statePos.y + panY_);
            ImVec2 nodeSize(150, 80);
            
            if (mousePos.x >= nodePos.x && mousePos.x <= nodePos.x + nodeSize.x &&
                mousePos.y >= nodePos.y && mousePos.y <= nodePos.y + nodeSize.y) {
                // Create transition
                Systems::Animation::StateTransition transition;
                transition.fromState = s_transitionFromState;
                transition.toState = stateName;
                transition.duration = 0.25f;
                currentAnimator_->AddTransition(transition);
                break;
            }
        }
        s_isCreatingTransition = false;
    }
}

void AnimatorWindow::HandleTransitionCreation() {
    if (!currentAnimator_ || selectedStateName_.empty()) {
        ImGui::Text("Select a state first");
        return;
    }
    
    // Show transition creation dialog
    static char toStateName[256] = "";
    static float duration = 0.25f;
    static bool hasExitTime = false;
    static float exitTime = 0.0f;
    
    if (ImGui::BeginPopupModal("CreateTransition", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("From: %s", selectedStateName_.c_str());
        ImGui::InputText("To State", toStateName, sizeof(toStateName));
        ImGui::DragFloat("Duration", &duration, 0.01f, 0.0f, 10.0f);
        ImGui::Checkbox("Has Exit Time", &hasExitTime);
        if (hasExitTime) {
            ImGui::DragFloat("Exit Time", &exitTime, 0.01f, 0.0f, 1.0f);
        }
        
        if (ImGui::Button("Create")) {
            if (strlen(toStateName) > 0) {
                Systems::Animation::StateTransition transition;
                transition.fromState = selectedStateName_;
                transition.toState = toStateName;
                transition.duration = duration;
                transition.hasExitTime = hasExitTime;
                transition.exitTime = exitTime;
                currentAnimator_->AddTransition(transition);
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    
    if (!ImGui::IsPopupOpen("CreateTransition")) {
        ImGui::OpenPopup("CreateTransition");
    }
}

ImVec2 AnimatorWindow::GetStatePosition(const std::string& stateName) {
    auto it = statePositions_.find(stateName);
    if (it != statePositions_.end()) {
        return it->second;
    }
    // Default position
    return ImVec2(100.0f, 100.0f);
}

void AnimatorWindow::SetStatePosition(const std::string& stateName, const ImVec2& position) {
    statePositions_[stateName] = position;
}

} // namespace UI
} // namespace Engine
