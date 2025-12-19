#pragma once

#include "Asset.h"
#include "../Renderer/RenderAPI.h"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <any>

namespace Engine {
namespace Asset {

/**
 * @brief Unity-style shader asset
 * 
 * Supports:
 * - ShaderLab syntax (.shader files)
 * - Shader variants (Keywords, Pass)
 * - SubShader and Pass management
 * - Properties definition
 * - Multi-pass rendering
 */
class ShaderAsset : public Asset {
public:
    enum class PropertyType {
        Float,
        Int,
        Vector,
        Color,
        Texture2D,
        Texture3D,
        TextureCube,
        Texture2DArray
    };

    struct PropertyAttribute {
        std::string name;  // e.g., "Range", "Toggle"
        std::vector<std::any> parameters;  // e.g., Range(0, 1) -> [0, 1]
    };

    struct Property {
        std::string name;
        PropertyType type;
        std::string displayName;
        std::any defaultValue;
        std::vector<PropertyAttribute> attributes;  // [Range], [Toggle], etc.
    };

    struct RenderState {
        Renderer::CullMode cullMode = Renderer::CullMode::Back;
        Renderer::BlendState blendState;
        bool depthTest = true;
        bool depthWrite = true;
        Renderer::CompareOp depthCompare = Renderer::CompareOp::Less;
    };

    struct Pass {
        std::string name;
        std::map<Renderer::ShaderStage, std::string> sourceCode;  // Vertex, Fragment, etc.
        RenderState renderState;
        std::map<std::string, std::string> tags;  // Tags { "LightMode" = "ForwardBase" }
    };

    struct SubShader {
        int lod = 0;
        std::vector<Pass> passes;
        std::map<std::string, std::string> tags;
    };

    ShaderAsset();
    ~ShaderAsset() override;

    // Unity API compatibility
    const std::vector<Property>& GetProperties() const { return m_properties; }
    const std::vector<SubShader>& GetSubShaders() const { return m_subShaders; }

    // Find pass
    Pass* FindPass(const std::string& passName);
    const Pass* FindPass(const std::string& passName) const;
    Pass* FindPassByTag(const std::string& tagKey, const std::string& tagValue);
    const Pass* FindPassByTag(const std::string& tagKey, const std::string& tagValue) const;

    // Shader variant
    std::shared_ptr<Renderer::IShader> GetVariant(const std::vector<std::string>& keywords);

    // Compile shader
    bool Compile(const std::string& shaderLabSource);

    // Set shader source
    void SetShaderLabSource(const std::string& source) { m_shaderLabSource = source; }
    const std::string& GetShaderLabSource() const { return m_shaderLabSource; }

    // Asset type
    std::string GetAssetType() const override { return "Shader"; }

private:
    std::vector<Property> m_properties;
    std::vector<SubShader> m_subShaders;
    std::map<std::vector<std::string>, std::shared_ptr<Renderer::IShader>> m_variants;
    std::string m_shaderLabSource;
};

} // namespace Asset
} // namespace Engine
