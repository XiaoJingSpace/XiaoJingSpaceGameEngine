#include "ShaderLabParser.h"
#include <sstream>
#include <cctype>
#include <algorithm>

namespace Engine {
namespace Asset {

ShaderLabParser::ParseResult ShaderLabParser::Parse(const std::string& shaderLabSource) {
    ParseResult result;

    if (shaderLabSource.empty()) {
        result.errorMessage = "Empty shader source";
        return result;
    }

    // Tokenize source
    auto tokens = Tokenize(shaderLabSource);

    // Find Shader name
    size_t shaderPos = shaderLabSource.find("Shader");
    if (shaderPos == std::string::npos) {
        result.errorMessage = "Shader keyword not found";
        return result;
    }

    // Find Properties block
    size_t propertiesStart = shaderLabSource.find("Properties");
    if (propertiesStart != std::string::npos) {
        size_t propertiesEnd = shaderLabSource.find("}", propertiesStart);
        if (propertiesEnd != std::string::npos) {
            std::string propertiesBlock = shaderLabSource.substr(
                propertiesStart, propertiesEnd - propertiesStart + 1);
            result.shader.m_properties = ParseProperties(propertiesBlock);
        }
    }

    // Find SubShader blocks
    result.shader.m_subShaders = ParseSubShaders(shaderLabSource);

    result.success = true;
    return result;
}

std::vector<ShaderAsset::Property> ShaderLabParser::ParseProperties(const std::string& propertiesBlock) {
    std::vector<ShaderAsset::Property> properties;

    // Simple parsing - find property declarations
    // Format: _MainTex ("Texture", 2D) = "white" {}
    size_t pos = 0;
    while ((pos = propertiesBlock.find("_", pos)) != std::string::npos) {
        size_t nameEnd = propertiesBlock.find_first_of(" \t\n", pos);
        if (nameEnd == std::string::npos) break;

        std::string propName = propertiesBlock.substr(pos, nameEnd - pos);

        // Find type
        size_t parenStart = propertiesBlock.find("(", nameEnd);
        if (parenStart == std::string::npos) break;

        size_t parenEnd = propertiesBlock.find(")", parenStart);
        if (parenEnd == std::string::npos) break;

        std::string typeStr = propertiesBlock.substr(parenStart + 1, parenEnd - parenStart - 1);
        
        ShaderAsset::Property prop;
        prop.name = propName;
        
        // Parse type
        if (typeStr.find("2D") != std::string::npos) {
            prop.type = ShaderAsset::PropertyType::Texture2D;
        } else if (typeStr.find("3D") != std::string::npos) {
            prop.type = ShaderAsset::PropertyType::Texture3D;
        } else if (typeStr.find("Cube") != std::string::npos) {
            prop.type = ShaderAsset::PropertyType::TextureCube;
        } else if (typeStr.find("Float") != std::string::npos) {
            prop.type = ShaderAsset::PropertyType::Float;
        } else if (typeStr.find("Int") != std::string::npos) {
            prop.type = ShaderAsset::PropertyType::Int;
        } else if (typeStr.find("Vector") != std::string::npos) {
            prop.type = ShaderAsset::PropertyType::Vector;
        } else if (typeStr.find("Color") != std::string::npos) {
            prop.type = ShaderAsset::PropertyType::Color;
        }

        properties.push_back(prop);
        pos = parenEnd;
    }

    return properties;
}

std::vector<ShaderAsset::SubShader> ShaderLabParser::ParseSubShaders(const std::string& shaderLabSource) {
    std::vector<ShaderAsset::SubShader> subShaders;

    size_t pos = 0;
    while ((pos = shaderLabSource.find("SubShader", pos)) != std::string::npos) {
        ShaderAsset::SubShader subShader;

        // Find LOD tag
        size_t lodPos = shaderLabSource.find("LOD", pos);
        if (lodPos != std::string::npos && lodPos < pos + 100) {
            // Extract LOD value: LOD 200
            size_t lodValueStart = lodPos + 3;  // Skip "LOD"
            while (lodValueStart < shaderLabSource.length() && 
                   (shaderLabSource[lodValueStart] == ' ' || shaderLabSource[lodValueStart] == '\t')) {
                lodValueStart++;
            }
            size_t lodValueEnd = lodValueStart;
            while (lodValueEnd < shaderLabSource.length() && 
                   IsDigit(shaderLabSource[lodValueEnd])) {
                lodValueEnd++;
            }
            if (lodValueEnd > lodValueStart) {
                std::string lodStr = shaderLabSource.substr(lodValueStart, lodValueEnd - lodValueStart);
                try {
                    subShader.lod = std::stoi(lodStr);
                } catch (...) {
                    // Invalid LOD value, use default
                }
            }
        }

        // Find Pass blocks
        size_t subShaderStart = pos;
        size_t subShaderEnd = shaderLabSource.find("}", subShaderStart);
        if (subShaderEnd == std::string::npos) break;

        std::string subShaderBlock = shaderLabSource.substr(subShaderStart, subShaderEnd - subShaderStart);

        // Find all Pass blocks
        size_t passPos = 0;
        while ((passPos = subShaderBlock.find("Pass", passPos)) != std::string::npos) {
            size_t passEnd = subShaderBlock.find("}", passPos);
            if (passEnd == std::string::npos) break;

            std::string passBlock = subShaderBlock.substr(passPos, passEnd - passPos + 1);
            ShaderAsset::Pass pass = ParsePass(passBlock);
            subShader.passes.push_back(pass);

            passPos = passEnd + 1;
        }

        subShaders.push_back(subShader);
        pos = subShaderEnd + 1;
    }

    return subShaders;
}

ShaderAsset::Pass ShaderLabParser::ParsePass(const std::string& passBlock) {
    ShaderAsset::Pass pass;

    // Extract shader code
    pass.sourceCode = ExtractShaderCode(passBlock);

    // Find tags
    size_t tagsStart = passBlock.find("Tags");
    if (tagsStart != std::string::npos) {
        size_t tagsEnd = passBlock.find("}", tagsStart);
        if (tagsEnd != std::string::npos) {
            std::string tagsBlock = passBlock.substr(tagsStart + 4, tagsEnd - tagsStart - 4);
            // Parse tags: "LightMode" = "ForwardBase"
            size_t pos = 0;
            while (pos < tagsBlock.length()) {
                // Skip whitespace
                while (pos < tagsBlock.length() && IsWhitespace(tagsBlock[pos])) {
                    pos++;
                }
                if (pos >= tagsBlock.length()) break;
                
                // Find tag name (in quotes or identifier)
                size_t nameStart = pos;
                if (tagsBlock[pos] == '"') {
                    nameStart++;
                    size_t nameEnd = tagsBlock.find('"', nameStart);
                    if (nameEnd == std::string::npos) break;
                    
                    std::string tagName = tagsBlock.substr(nameStart, nameEnd - nameStart);
                    pos = nameEnd + 1;
                    
                    // Skip whitespace and equals
                    while (pos < tagsBlock.length() && 
                           (IsWhitespace(tagsBlock[pos]) || tagsBlock[pos] == '=')) {
                        pos++;
                    }
                    
                    // Find tag value
                    if (pos < tagsBlock.length() && tagsBlock[pos] == '"') {
                        pos++;
                        size_t valueEnd = tagsBlock.find('"', pos);
                        if (valueEnd != std::string::npos) {
                            std::string tagValue = tagsBlock.substr(pos, valueEnd - pos);
                            pass.tags[tagName] = tagValue;
                            pos = valueEnd + 1;
                        }
                    }
                } else {
                    // Not a quoted tag, skip to next
                    while (pos < tagsBlock.length() && 
                           tagsBlock[pos] != '=' && tagsBlock[pos] != '}') {
                        pos++;
                    }
                }
            }
        }
    }

    return pass;
}

std::map<Renderer::ShaderStage, std::string> ShaderLabParser::ExtractShaderCode(const std::string& passBlock) {
    std::map<Renderer::ShaderStage, std::string> code;

    // Find CGPROGRAM or HLSLPROGRAM
    size_t programStart = passBlock.find("CGPROGRAM");
    if (programStart == std::string::npos) {
        programStart = passBlock.find("HLSLPROGRAM");
    }
    if (programStart == std::string::npos) {
        programStart = passBlock.find("GLSLPROGRAM");
    }

    if (programStart == std::string::npos) {
        return code;
    }

    size_t programEnd = passBlock.find("ENDCG", programStart);
    if (programEnd == std::string::npos) {
        programEnd = passBlock.find("ENDHLSL", programStart);
    }
    if (programEnd == std::string::npos) {
        programEnd = passBlock.find("ENDGLSL", programStart);
    }

    if (programEnd == std::string::npos) {
        return code;
    }

    std::string shaderCode = passBlock.substr(programStart, programEnd - programStart);

    // Extract shader stages based on #pragma directives
    size_t vertexPos = shaderCode.find("#pragma vertex");
    size_t fragmentPos = shaderCode.find("#pragma fragment");
    size_t geometryPos = shaderCode.find("#pragma geometry");
    size_t computePos = shaderCode.find("#pragma compute");

    // Extract each shader stage
    // Find the start of each stage (after #pragma directive)
    auto extractStage = [&](size_t pragmaPos, Renderer::ShaderStage stage) {
        if (pragmaPos == std::string::npos) return;
        
        // Find the function name after #pragma vertex FunctionName
        size_t funcStart = pragmaPos;
        while (funcStart < shaderCode.length() && 
               (shaderCode[funcStart] == ' ' || shaderCode[funcStart] == '\t' || 
                shaderCode[funcStart] == '\n' || shaderCode[funcStart] == '\r')) {
            funcStart++;
        }
        
        // Extract from pragma to end of program block
        // For now, use the entire shader code block
        // A more sophisticated parser would extract only the relevant function
        code[stage] = shaderCode;
    };
    
    extractStage(vertexPos, Renderer::ShaderStage::Vertex);
    extractStage(fragmentPos, Renderer::ShaderStage::Fragment);
    extractStage(geometryPos, Renderer::ShaderStage::Geometry);
    extractStage(computePos, Renderer::ShaderStage::Compute);
    
    // If no pragma found, assume it's a combined vertex+fragment shader
    if (code.empty() && !shaderCode.empty()) {
        code[Renderer::ShaderStage::Vertex] = shaderCode;
        code[Renderer::ShaderStage::Fragment] = shaderCode;
    }

    return code;
}

std::vector<ShaderLabParser::Token> ShaderLabParser::Tokenize(const std::string& source) {
    std::vector<Token> tokens;
    // TODO: Implement full tokenizer
    return tokens;
}

std::string ShaderLabParser::Trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, last - first + 1);
}

std::vector<std::string> ShaderLabParser::Split(const std::string& str, char delimiter) {
    std::vector<std::string> result;
    std::stringstream ss(str);
    std::string item;
    while (std::getline(ss, item, delimiter)) {
        result.push_back(item);
    }
    return result;
}

bool ShaderLabParser::IsWhitespace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

bool ShaderLabParser::IsAlpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool ShaderLabParser::IsDigit(char c) {
    return c >= '0' && c <= '9';
}

bool ShaderLabParser::IsAlphaNumeric(char c) {
    return IsAlpha(c) || IsDigit(c);
}

} // namespace Asset
} // namespace Engine
