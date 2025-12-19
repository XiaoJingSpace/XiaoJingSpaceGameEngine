#include "ShaderEditorWindow.h"
#include "../ShaderGraphEditor.h"
#include "../../../Asset/ShaderAsset.h"
#include "../../../Asset/AssetDatabase.h"
#include "../../EditorUtility.h"
#include "../../../Core/Log.h"
#include <imgui.h>
#include <algorithm>
#include <sstream>
#include <memory>

namespace Engine {
namespace UI {

// Shader keywords for syntax highlighting
static const std::vector<std::string> SHADER_KEYWORDS = {
    "Shader", "Properties", "SubShader", "Pass", "CGPROGRAM", "ENDCG",
    "HLSLPROGRAM", "ENDHLSL", "Tags", "LOD", "RenderType", "Queue",
    "Blend", "Cull", "ZTest", "ZWrite", "ColorMask", "Stencil",
    "float", "float2", "float3", "float4", "half", "half2", "half3", "half4",
    "int", "int2", "int3", "int4", "bool", "sampler2D", "sampler3D", "samplerCUBE",
    "struct", "void", "return", "if", "else", "for", "while", "do", "switch", "case",
    "uniform", "varying", "attribute", "in", "out", "inout",
    "vec2", "vec3", "vec4", "mat2", "mat3", "mat4",
    "texture2D", "texture3D", "textureCube", "tex2D", "texCUBE",
    "sin", "cos", "tan", "asin", "acos", "atan", "atan2",
    "pow", "exp", "log", "sqrt", "abs", "min", "max", "clamp", "lerp", "smoothstep",
    "dot", "cross", "normalize", "length", "distance", "reflect", "refract",
    "mul", "transpose", "inverse", "determinant",
    "UNITY_MATRIX_MVP", "UNITY_MATRIX_MV", "UNITY_MATRIX_V", "UNITY_MATRIX_P",
    "UNITY_MATRIX_VP", "UNITY_MATRIX_T_MV", "UNITY_MATRIX_IT_MV",
    "UNITY_LIGHTMODEL_AMBIENT", "UNITY_LIGHTMODEL_COLOR",
    "appdata_base", "appdata_tan", "appdata_full", "v2f", "v2f_img"
};

ShaderEditorWindow::ShaderEditorWindow() {
    SetTitle("Shader Editor");
    SetSize(1200, 800);
    shaderGraphEditor_ = std::make_unique<ShaderGraphEditor>();
}

void ShaderEditorWindow::OnEnable() {
    currentShader_ = nullptr;
    shaderSource_.clear();
    sourceModified_ = false;
    isCompiling_ = false;
    compilationError_.clear();
}

void ShaderEditorWindow::OnDisable() {
    currentShader_ = nullptr;
}

void ShaderEditorWindow::OnGUI() {
    // Check for selected shader asset
    if (!currentShader_) {
        ImGui::Text("No shader selected");
        ImGui::Text("Select a ShaderAsset in the Project panel to edit");
        return;
    }
    
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Main content area
    ImVec2 contentSize = ImGui::GetContentRegionAvail();
    
    // Shader editor (left panel)
    ImGui::BeginChild("ShaderEditor", ImVec2(contentSize.x * 0.6f, contentSize.y), true);
    RenderShaderEditor();
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Properties and preview (right panel)
    ImGui::BeginChild("PropertiesPreview", ImVec2(contentSize.x * 0.4f - 10, contentSize.y), true);
    
    if (ImGui::BeginTabBar("ShaderTabs")) {
        if (ImGui::BeginTabItem("Properties")) {
            RenderShaderProperties();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Preview")) {
            RenderShaderPreview();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Graph")) {
            RenderShaderGraph();
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
    
    ImGui::EndChild();
}

void ShaderEditorWindow::RenderToolbar() {
    // Compile button
    if (ImGui::Button("Compile")) {
        CompileShader();
    }
    ImGui::SameLine();
    
    // Save button
    if (ImGui::Button("Save")) {
        SaveShader();
    }
    ImGui::SameLine();
    
    // Load button
    if (ImGui::Button("Load")) {
        LoadShader();
    }
    ImGui::SameLine();
    
    ImGui::Separator();
    ImGui::SameLine();
    
    // Show compilation status
    if (isCompiling_) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Compiling...");
    } else if (!compilationError_.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Compilation Error");
    } else if (currentShader_) {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Compiled Successfully");
    }
    
    ImGui::SameLine();
    
    // Show modified indicator
    if (sourceModified_) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "*");
    }
}

void ShaderEditorWindow::RenderShaderEditor() {
    ImGui::Text("Shader Source Code");
    ImGui::Separator();
    
    // Text editor area
    ImVec2 editorSize = ImGui::GetContentRegionAvail();
    editorSize.y -= 30; // Space for status bar
    
    // Multi-line text input
    static char textBuffer[65536] = {0};
    if (shaderSource_.size() < sizeof(textBuffer)) {
        strncpy_s(textBuffer, sizeof(textBuffer), shaderSource_.c_str(), _TRUNCATE);
    }
    
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 4));
    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]); // Monospace font if available
    
    if (ImGui::InputTextMultiline("##ShaderSource", textBuffer, sizeof(textBuffer), 
                                  editorSize, ImGuiInputTextFlags_AllowTabInput)) {
        shaderSource_ = textBuffer;
        sourceModified_ = true;
    }
    
    ImGui::PopFont();
    ImGui::PopStyleVar();
    
    // Status bar
    ImGui::Separator();
    ImGui::Text("Lines: %zu | Characters: %zu", 
                std::count(shaderSource_.begin(), shaderSource_.end(), '\n') + 1,
                shaderSource_.size());
    
    // Show compilation error if any
    if (!compilationError_.empty()) {
        ImGui::Separator();
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Error: %s", compilationError_.c_str());
    }
}

void ShaderEditorWindow::RenderShaderProperties() {
    if (!currentShader_) return;
    
    ImGui::Text("Shader Properties");
    ImGui::Separator();
    
    const auto& properties = currentShader_->GetProperties();
    
    if (properties.empty()) {
        ImGui::Text("No properties defined");
        return;
    }
    
    // Display properties
    for (const auto& prop : properties) {
        ImGui::Text("%s (%s)", prop.displayName.c_str(), prop.name.c_str());
        
        // Display property type
        const char* typeName = "Unknown";
        switch (prop.type) {
            case Asset::ShaderAsset::PropertyType::Float: typeName = "Float"; break;
            case Asset::ShaderAsset::PropertyType::Int: typeName = "Int"; break;
            case Asset::ShaderAsset::PropertyType::Vector: typeName = "Vector"; break;
            case Asset::ShaderAsset::PropertyType::Color: typeName = "Color"; break;
            case Asset::ShaderAsset::PropertyType::Texture2D: typeName = "Texture2D"; break;
            case Asset::ShaderAsset::PropertyType::Texture3D: typeName = "Texture3D"; break;
            case Asset::ShaderAsset::PropertyType::TextureCube: typeName = "TextureCube"; break;
            case Asset::ShaderAsset::PropertyType::Texture2DArray: typeName = "Texture2DArray"; break;
        }
        ImGui::Text("  Type: %s", typeName);
        
        // Display attributes
        if (!prop.attributes.empty()) {
            ImGui::Text("  Attributes:");
            for (const auto& attr : prop.attributes) {
                ImGui::Text("    - %s", attr.name.c_str());
            }
        }
        
        ImGui::Separator();
    }
}

void ShaderEditorWindow::RenderShaderPreview() {
    if (!currentShader_) return;
    
    ImGui::Text("Shader Preview");
    ImGui::Separator();
    
    // Preview area
    ImVec2 previewSize = ImGui::GetContentRegionAvail();
    previewSize.y -= 100; // Space for controls
    
    // Draw preview placeholder
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImU32 bgColor = IM_COL32(50, 50, 50, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + previewSize.x, canvasPos.y + previewSize.y), bgColor);
    
    // Draw preview sphere/object
    ImVec2 center(canvasPos.x + previewSize.x * 0.5f, canvasPos.y + previewSize.y * 0.5f);
    float radius = std::min(previewSize.x, previewSize.y) * 0.3f;
    drawList->AddCircleFilled(center, radius, IM_COL32(150, 150, 150, 255));
    
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x,
                               canvasPos.y - ImGui::GetWindowPos().y + previewSize.y));
    
    // Preview controls
    ImGui::Text("Preview Controls");
    // Placeholder for preview controls (rotation, zoom, etc.)
}

void ShaderEditorWindow::RenderShaderGraph() {
    ImGui::Text("Shader Graph");
    ImGui::Separator();
    
    if (!currentShader_) {
        ImGui::Text("No shader selected");
        return;
    }
    
    // Render shader graph editor
    ImVec2 graphSize = ImGui::GetContentRegionAvail();
    graphSize.y -= 30; // Space for controls
    
    if (shaderGraphEditor_) {
        shaderGraphEditor_->Render(currentShader_.get(), graphSize);
    }
}

void ShaderEditorWindow::CompileShader() {
    if (!currentShader_ || shaderSource_.empty()) return;
    
    isCompiling_ = true;
    compilationError_.clear();
    
    // Compile shader
    if (currentShader_->Compile(shaderSource_)) {
        compilationError_.clear();
        sourceModified_ = false;
    } else {
        compilationError_ = "Compilation failed. Check shader syntax.";
    }
    
    isCompiling_ = false;
}

void ShaderEditorWindow::SaveShader() {
    if (!currentShader_) return;
    
    // Save shader source
    currentShader_->SetShaderLabSource(shaderSource_);
    
    // Mark asset as dirty
    EditorUtility::SetDirty(currentShader_.get());
    
    sourceModified_ = false;
}

void ShaderEditorWindow::LoadShader() {
    if (!currentShader_) return;
    
    // Load shader source
    shaderSource_ = currentShader_->GetShaderLabSource();
    sourceModified_ = false;
    compilationError_.clear();
}

bool ShaderEditorWindow::IsKeyword(const std::string& word) {
    return std::find(SHADER_KEYWORDS.begin(), SHADER_KEYWORDS.end(), word) != SHADER_KEYWORDS.end();
}

bool ShaderEditorWindow::IsStringLiteral(const std::string& text, size_t pos) {
    // Check if position is inside a string literal
    // Simplified implementation
    return false;
}

bool ShaderEditorWindow::IsComment(const std::string& text, size_t pos) {
    // Check if position is inside a comment
    // Simplified implementation
    return false;
}

void ShaderEditorWindow::ApplySyntaxHighlighting(const std::string& text, ImVec2 startPos) {
    // Apply syntax highlighting to shader code
    // This would require a more sophisticated text editor integration
    // For now, basic keyword highlighting is done during rendering
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    
    // Simple keyword highlighting (would need proper tokenization in full implementation)
    std::istringstream iss(text);
    std::string word;
    size_t lineNum = 0;
    float lineHeight = ImGui::GetTextLineHeight();
    
    while (std::getline(iss, word)) {
        // Check for keywords in line
        for (const auto& keyword : SHADER_KEYWORDS) {
            size_t pos = word.find(keyword);
            if (pos != std::string::npos) {
                // Would highlight keyword here
                // In full implementation, would use proper text editor with syntax highlighting
            }
        }
        lineNum++;
    }
}

} // namespace UI
} // namespace Engine
