#include "ShaderGraphEditor.h"
#include "../../Asset/ShaderAsset.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace Engine {
namespace UI {

ShaderGraphEditor::ShaderGraphEditor() {
    zoomLevel_ = 1.0f;
    panX_ = 0.0f;
    panY_ = 0.0f;
}

bool ShaderGraphEditor::Render(Asset::ShaderAsset* shader, const ImVec2& size) {
    if (!shader) return false;
    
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
    
    // Build node map for quick lookup
    std::map<std::string, Node> nodeMap;
    for (const auto& node : nodes_) {
        nodeMap[node.id] = node;
    }
    
    // Draw connections
    for (const auto& connection : connections_) {
        DrawConnection(connection, nodeMap, canvasPos);
    }
    
    // Draw nodes
    for (const auto& node : nodes_) {
        DrawNode(node, canvasPos);
    }
    
    // Handle interaction
    if (HandleNodeInteraction(canvasPos, canvasSize)) {
        modified = true;
    }
    
    // Update cursor position
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x, 
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y));
    
    return modified;
}

void ShaderGraphEditor::DrawNode(const Node& node, const ImVec2& canvasPos) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    ImVec2 nodePos(canvasPos.x + node.position.x, canvasPos.y + node.position.y);
    ImVec2 nodeSize = node.size;
    
    bool isSelected = (selectedNodeId_ == node.id);
    
    ImU32 bgColor = isSelected ? IM_COL32(100, 150, 200, 255) : IM_COL32(60, 60, 60, 255);
    ImU32 borderColor = isSelected ? IM_COL32(255, 255, 255, 255) : IM_COL32(150, 150, 150, 255);
    
    // Draw node background
    drawList->AddRectFilled(nodePos, ImVec2(nodePos.x + nodeSize.x, nodePos.y + nodeSize.y), bgColor);
    drawList->AddRect(nodePos, ImVec2(nodePos.x + nodeSize.x, nodePos.y + nodeSize.y), borderColor, 0.0f, 0, 2.0f);
    
    // Draw node title
    ImVec2 titlePos(nodePos.x + 10, nodePos.y + 5);
    drawList->AddText(titlePos, IM_COL32(255, 255, 255, 255), node.type.c_str());
    
    // Draw input/output ports
    // Placeholder - would draw port circles
}

void ShaderGraphEditor::DrawConnection(const Connection& connection, const std::map<std::string, Node>& nodeMap,
                                      const ImVec2& canvasPos) {
    auto fromIt = nodeMap.find(connection.fromNodeId);
    auto toIt = nodeMap.find(connection.toNodeId);
    
    if (fromIt == nodeMap.end() || toIt == nodeMap.end()) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    const Node& fromNode = fromIt->second;
    const Node& toNode = toIt->second;
    
    ImVec2 fromPos(canvasPos.x + fromNode.position.x + fromNode.size.x, 
                   canvasPos.y + fromNode.position.y + fromNode.size.y * 0.5f);
    ImVec2 toPos(canvasPos.x + toNode.position.x, 
                canvasPos.y + toNode.position.y + toNode.size.y * 0.5f);
    
    // Draw bezier curve
    ImVec2 p1(fromPos.x + 50, fromPos.y);
    ImVec2 p2(toPos.x - 50, toPos.y);
    
    // Draw curve using multiple line segments
    ImU32 lineColor = IM_COL32(200, 200, 200, 255);
    int segments = 20;
    for (int i = 0; i < segments; ++i) {
        float t1 = static_cast<float>(i) / static_cast<float>(segments);
        float t2 = static_cast<float>(i + 1) / static_cast<float>(segments);
        
        float mt1 = 1.0f - t1;
        float mt2 = 1.0f - t2;
        
        ImVec2 pt1 = ImVec2(
            mt1 * mt1 * mt1 * fromPos.x + 3 * mt1 * mt1 * t1 * p1.x + 3 * mt1 * t1 * t1 * p2.x + t1 * t1 * t1 * toPos.x,
            mt1 * mt1 * mt1 * fromPos.y + 3 * mt1 * mt1 * t1 * p1.y + 3 * mt1 * t1 * t1 * p2.y + t1 * t1 * t1 * toPos.y
        );
        ImVec2 pt2 = ImVec2(
            mt2 * mt2 * mt2 * fromPos.x + 3 * mt2 * mt2 * t2 * p1.x + 3 * mt2 * t2 * t2 * p2.x + t2 * t2 * t2 * toPos.x,
            mt2 * mt2 * mt2 * fromPos.y + 3 * mt2 * mt2 * t2 * p1.y + 3 * mt2 * t2 * t2 * p2.y + t2 * t2 * t2 * toPos.y
        );
        
        drawList->AddLine(pt1, pt2, lineColor, 2.0f);
    }
}

bool ShaderGraphEditor::HandleNodeInteraction(const ImVec2& canvasPos, const ImVec2& canvasSize) {
    ImGuiIO& io = ImGui::GetIO();
    bool modified = false;
    
    // Handle mouse interaction
    ImVec2 mousePos = io.MousePos;
    
    // Check if mouse is over canvas
    if (mousePos.x < canvasPos.x || mousePos.x > canvasPos.x + canvasSize.x ||
        mousePos.y < canvasPos.y || mousePos.y > canvasPos.y + canvasSize.y) {
        return false;
    }
    
    // Handle node dragging
    if (io.MouseDown[0] && !isDragging_ && !selectedNodeId_.empty()) {
        isDragging_ = true;
        draggedNode_ = selectedNodeId_;
        dragStartPos_ = mousePos;
    }
    
    if (isDragging_ && io.MouseDown[0] && !draggedNode_.empty()) {
        ImVec2 delta = ImVec2(mousePos.x - dragStartPos_.x, mousePos.y - dragStartPos_.y);
        
        for (auto& node : nodes_) {
            if (node.id == draggedNode_) {
                node.position.x += delta.x;
                node.position.y += delta.y;
                modified = true;
                break;
            }
        }
        
        dragStartPos_ = mousePos;
    }
    
    if (!io.MouseDown[0]) {
        isDragging_ = false;
        draggedNode_.clear();
    }
    
    // Handle right-click context menu
    if (io.MouseClicked[1]) {
        // Show context menu for creating nodes
        // Placeholder
    }
    
    return modified;
}

void ShaderGraphEditor::CreateNode(const std::string& type, const ImVec2& position) {
    Node node;
    node.id = "node_" + std::to_string(nodes_.size());
    node.type = type;
    node.position = position;
    node.size = ImVec2(150, 100);
    nodes_.push_back(node);
}

void ShaderGraphEditor::DeleteNode(const std::string& nodeId) {
    nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(),
                                [&nodeId](const Node& n) { return n.id == nodeId; }),
                 nodes_.end());
    
    // Remove connections involving this node
    connections_.erase(std::remove_if(connections_.begin(), connections_.end(),
                                     [&nodeId](const Connection& c) {
                                         return c.fromNodeId == nodeId || c.toNodeId == nodeId;
                                     }),
                     connections_.end());
}

void ShaderGraphEditor::CreateConnection(const std::string& fromNode, const std::string& fromPort,
                                        const std::string& toNode, const std::string& toPort) {
    Connection connection;
    connection.fromNodeId = fromNode;
    connection.fromPort = fromPort;
    connection.toNodeId = toNode;
    connection.toPort = toPort;
    connections_.push_back(connection);
}

} // namespace UI
} // namespace Engine
