#pragma once

#include "../EditorWindow.h"
#include "../ShaderGraphEditor.h"
#include "../../../Asset/ShaderAsset.h"
#include <memory>
#include <string>

namespace Engine {
namespace UI {

/**
 * @brief Shader Editor Window
 * 
 * Unity-style shader editor for editing shader code
 * Supports syntax highlighting, shader preview, and property editing
 */
class ShaderEditorWindow : public EditorWindow {
public:
    ShaderEditorWindow();
    ~ShaderEditorWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    // Current shader being edited
    std::shared_ptr<Asset::ShaderAsset> currentShader_;
    
    // Shader source code
    std::string shaderSource_;
    bool sourceModified_ = false;
    
    // Compilation state
    bool isCompiling_ = false;
    std::string compilationError_;
    
    // Shader graph editor
    std::unique_ptr<ShaderGraphEditor> shaderGraphEditor_;
    
    // UI rendering
    void RenderToolbar();
    void RenderShaderEditor();
    void RenderShaderProperties();
    void RenderShaderPreview();
    void RenderShaderGraph();
    
    // Shader editing
    void CompileShader();
    void SaveShader();
    void LoadShader();
    
    // Syntax highlighting helpers
    void ApplySyntaxHighlighting(const std::string& text, ImVec2 startPos);
    bool IsKeyword(const std::string& word);
    bool IsStringLiteral(const std::string& text, size_t pos);
    bool IsComment(const std::string& text, size_t pos);
};

} // namespace UI
} // namespace Engine
