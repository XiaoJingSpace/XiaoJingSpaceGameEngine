#include "StateMachineEditor.h"
#include "../../Systems/Animation/Animator.h"
#include <imgui.h>
#include <map>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

StateMachineEditor::StateMachineEditor() {
}

bool StateMachineEditor::Render(Systems::Animation::Animator* animator, const ImVec2& size) {
    if (!animator) return false;
    
    bool modified = false;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(40, 40, 40, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw grid
    float gridSize = 20.0f * zoomLevel_;
    ImU32 gridColor = IM_COL32(60, 60, 60, 255);
    
    for (float x = panX_; x < canvasSize.x; x += gridSize) {
        drawList->AddLine(ImVec2(canvasPos.x + x, canvasPos.y), 
                         ImVec2(canvasPos.x + x, canvasPos.y + canvasSize.y), gridColor);
    }
    for (float y = panY_; y < canvasSize.y; y += gridSize) {
        drawList->AddLine(ImVec2(canvasPos.x, canvasPos.y + y), 
                         ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + y), gridColor);
    }
    
    // Draw states and transitions
    // Note: Would need access to animator's internal state map
    // For now, placeholder rendering
    
    // Handle interaction
    if (HandleStateInteraction(canvasPos, canvasSize)) {
        modified = true;
    }
    
    // Update cursor position
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x, 
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y));
    
    return modified;
}

void StateMachineEditor::DrawStateNode(const std::string& stateName, const Systems::Animation::AnimationState& state,
                                      const ImVec2& position, const ImVec2& canvasPos) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    ImVec2 nodeSize(150, 80);
    ImVec2 nodePos(canvasPos.x + position.x, canvasPos.y + position.y);
    
    bool isSelected = (selectedStateName_ == stateName);
    bool isDefault = state.isDefaultState;
    
    ImU32 bgColor = isSelected ? IM_COL32(100, 150, 200, 255) : IM_COL32(60, 60, 60, 255);
    ImU32 borderColor = isDefault ? IM_COL32(255, 200, 0, 255) : IM_COL32(150, 150, 150, 255);
    
    // Draw node background
    drawList->AddRectFilled(nodePos, ImVec2(nodePos.x + nodeSize.x, nodePos.y + nodeSize.y), bgColor);
    drawList->AddRect(nodePos, ImVec2(nodePos.x + nodeSize.x, nodePos.y + nodeSize.y), borderColor, 0.0f, 0, 2.0f);
    
    // Draw state name
    ImVec2 textPos(nodePos.x + 10, nodePos.y + 10);
    drawList->AddText(textPos, IM_COL32(255, 255, 255, 255), stateName.c_str());
}

void StateMachineEditor::DrawTransition(const Systems::Animation::StateTransition& transition,
                                        const ImVec2& fromPos, const ImVec2& toPos, const ImVec2& canvasPos) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    ImVec2 fromScreen(canvasPos.x + fromPos.x, canvasPos.y + fromPos.y);
    ImVec2 toScreen(canvasPos.x + toPos.x, canvasPos.y + toPos.y);
    
    // Draw arrow line
    ImU32 lineColor = IM_COL32(200, 200, 200, 255);
    drawList->AddLine(fromScreen, toScreen, lineColor, 2.0f);
    
    // Draw arrow head
    ImVec2 dir(toScreen.x - fromScreen.x, toScreen.y - fromScreen.y);
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len > 0.0f) {
        dir.x /= len;
        dir.y /= len;
        
        ImVec2 arrowHead = ImVec2(toScreen.x - dir.x * 10, toScreen.y - dir.y * 10);
        // Draw arrow head triangle (simplified)
        ImVec2 perp(-dir.y, dir.x);
        ImVec2 p1 = ImVec2(arrowHead.x - dir.x * 5 + perp.x * 5, arrowHead.y - dir.y * 5 + perp.y * 5);
        ImVec2 p2 = ImVec2(arrowHead.x - dir.x * 5 - perp.x * 5, arrowHead.y - dir.y * 5 - perp.y * 5);
        drawList->AddTriangleFilled(p1, p2, arrowHead, lineColor);
    }
}

bool StateMachineEditor::HandleStateInteraction(const ImVec2& canvasPos, const ImVec2& canvasSize) {
    ImGuiIO& io = ImGui::GetIO();
    bool modified = false;
    
    // Handle mouse interaction
    ImVec2 mousePos = io.MousePos;
    
    // Check if mouse is over canvas
    if (mousePos.x < canvasPos.x || mousePos.x > canvasPos.x + canvasSize.x ||
        mousePos.y < canvasPos.y || mousePos.y > canvasPos.y + canvasSize.y) {
        return false;
    }
    
    // Handle dragging
    if (io.MouseDown[0] && !isDragging_ && !selectedStateName_.empty()) {
        isDragging_ = true;
        draggedState_ = selectedStateName_;
        dragStartPos_ = mousePos;
    }
    
    if (isDragging_ && io.MouseDown[0] && !draggedState_.empty()) {
        ImVec2 delta = ImVec2(mousePos.x - dragStartPos_.x, mousePos.y - dragStartPos_.y);
        ImVec2 currentPos = GetStatePosition(draggedState_);
        SetStatePosition(draggedState_, ImVec2(currentPos.x + delta.x, currentPos.y + delta.y));
        dragStartPos_ = mousePos;
        modified = true;
    }
    
    if (!io.MouseDown[0]) {
        isDragging_ = false;
        draggedState_.clear();
    }
    
    return modified;
}

ImVec2 StateMachineEditor::GetStatePosition(const std::string& stateName) {
    auto it = statePositions_.find(stateName);
    if (it != statePositions_.end()) {
        return it->second;
    }
    // Default position
    return ImVec2(100.0f, 100.0f);
}

void StateMachineEditor::SetStatePosition(const std::string& stateName, const ImVec2& position) {
    statePositions_[stateName] = position;
}

} // namespace UI
} // namespace Engine
