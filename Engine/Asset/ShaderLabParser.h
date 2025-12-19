#pragma once

#include "ShaderAsset.h"
#include <string>
#include <vector>
#include <map>

namespace Engine {
namespace Asset {

/**
 * @brief ShaderLab syntax parser
 * 
 * Parses Unity ShaderLab syntax:
 * - Properties block
 * - SubShader block
 * - Pass block
 * - CGPROGRAM/HLSLPROGRAM/GLSLPROGRAM
 * - Tags and RenderState
 */
class ShaderLabParser {
public:
    struct ParseResult {
        bool success = false;
        std::string errorMessage;
        ShaderAsset shader;
    };

    // Parse ShaderLab source
    static ParseResult Parse(const std::string& shaderLabSource);

    // Parse Properties block
    static std::vector<ShaderAsset::Property> ParseProperties(const std::string& propertiesBlock);

    // Parse SubShader block
    static std::vector<ShaderAsset::SubShader> ParseSubShaders(const std::string& shaderLabSource);

    // Parse Pass block
    static ShaderAsset::Pass ParsePass(const std::string& passBlock);

    // Extract shader code (CGPROGRAM/HLSLPROGRAM, etc.)
    static std::map<Renderer::ShaderStage, std::string> ExtractShaderCode(const std::string& passBlock);

private:
    // Token types for lexer
    enum class TokenType {
        Identifier,
        String,
        Number,
        LeftBrace,
        RightBrace,
        LeftParen,
        RightParen,
        LeftBracket,
        RightBracket,
        Equals,
        Comma,
        Semicolon,
        EndOfFile
    };

    struct Token {
        TokenType type;
        std::string value;
        size_t line;
        size_t column;
    };

    // Lexer
    static std::vector<Token> Tokenize(const std::string& source);

    // Helper functions
    static std::string Trim(const std::string& str);
    static std::vector<std::string> Split(const std::string& str, char delimiter);
    static bool IsWhitespace(char c);
    static bool IsAlpha(char c);
    static bool IsDigit(char c);
    static bool IsAlphaNumeric(char c);
};

} // namespace Asset
} // namespace Engine
