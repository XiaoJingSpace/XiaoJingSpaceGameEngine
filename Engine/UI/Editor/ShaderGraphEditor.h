#pragma once

#include "../../Asset/ShaderAsset.h"
#include <imgui.h>
#include <string>
#include <vector>
#include <map>

namespace Engine {
namespace UI {

/**
 * @brief Shader Graph Editor Component
 * 
 * Node-based shader editor similar to Unity Shader Graph
 * Used by ShaderEditorWindow
 */
class ShaderGraphEditor {
public:
    struct Node {
        std::string id;
        std::string type; // "Input", "Output", "Multiply", "Add", etc.
        ImVec2 position;
        ImVec2 size;
        std::map<std::string, std::string> properties; // Node properties
        std::vector<std::string> inputPorts;
        std::vector<std::string> outputPorts;
    };
    
    struct Connection {
        std::string fromNodeId;
        std::string fromPort;
        std::string toNodeId;
        std::string toPort;
    };
    
    ShaderGraphEditor();
    ~ShaderGraphEditor() = default;
    
    /**
     * @brief Render shader graph editor
     * @param shader Shader asset to edit
     * @param size Editor size
     * @return True if graph was modified
     */
    bool Render(Asset::ShaderAsset* shader, const ImVec2& size);
    
    /**
     * @brief Set pan offset
     */
    void SetPan(float x, float y) {
        panX_ = x;
        panY_ = y;
    }
    
    /**
     * @brief Set zoom level
     */
    void SetZoom(float zoom) {
        zoomLevel_ = zoom;
    }

private:
    // View settings
    float panX_ = 0.0f;
    float panY_ = 0.0f;
    float zoomLevel_ = 1.0f;
    
    // Graph data
    std::vector<Node> nodes_;
    std::vector<Connection> connections_;
    
    // Selection
    std::string selectedNodeId_;
    
    // Interaction state
    bool isDragging_ = false;
    std::string draggedNode_;
    ImVec2 dragStartPos_;
    bool isConnecting_ = false;
    std::string connectionStartNode_;
    std::string connectionStartPort_;
    
    // Helper methods
    void DrawNode(const Node& node, const ImVec2& canvasPos);
    void DrawConnection(const Connection& connection, const std::map<std::string, Node>& nodeMap, const ImVec2& canvasPos);
    bool HandleNodeInteraction(const ImVec2& canvasPos, const ImVec2& canvasSize);
    void CreateNode(const std::string& type, const ImVec2& position);
    void DeleteNode(const std::string& nodeId);
    void CreateConnection(const std::string& fromNode, const std::string& fromPort,
                         const std::string& toNode, const std::string& toPort);
};

} // namespace UI
} // namespace Engine
