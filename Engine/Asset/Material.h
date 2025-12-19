#pragma once

#include "Asset.h"
#include "ShaderAsset.h"
#include "TextureAsset.h"
#include "../Renderer/RenderAPI.h"
#include "../Core/Math/Vector3d.h"
#include "../Core/Math/Matrix4d.h"
#include <string>
#include <map>
#include <set>
#include <memory>
#include <any>

namespace Engine {
namespace Asset {

// Forward declaration
class ShaderAsset;

/**
 * @brief Color structure (RGBA, float)
 */
struct Color {
    float r, g, b, a;

    Color() : r(0.0f), g(0.0f), b(0.0f), a(1.0f) {}
    Color(float r, float g, float b, float a = 1.0f) : r(r), g(g), b(b), a(a) {}
};

/**
 * @brief Unity-style material asset
 * 
 * Features:
 * - Associate with Shader
 * - Manage Shader property values (textures, colors, floats, etc.)
 * - Render state settings (Cull Mode, Blend Mode, etc.)
 * - Material instantiation (Material Instance)
 * - Material variants (Shader Keywords)
 */
class Material : public Asset {
public:
    Material();
    Material(ShaderAsset* shader);
    Material(const Material& other);  // Create instance
    ~Material() override;

    // Unity API compatibility
    ShaderAsset* shader() const { return m_shader; }
    void setShader(ShaderAsset* shader);

    // Property access
    bool HasProperty(const std::string& propertyName) const;

    // Set property values
    void SetFloat(const std::string& name, float value);
    void SetInt(const std::string& name, int value);
    void SetVector(const std::string& name, const Math::Vector3d& value);
    void SetVector4(const std::string& name, float x, float y, float z, float w);
    void SetColor(const std::string& name, const Color& value);
    void SetTexture(const std::string& name, TextureAsset* texture);
    void SetMatrix(const std::string& name, const Math::Matrix4d& value);

    // Get property values
    float GetFloat(const std::string& name) const;
    int GetInt(const std::string& name) const;
    Math::Vector3d GetVector(const std::string& name) const;
    Color GetColor(const std::string& name) const;
    TextureAsset* GetTexture(const std::string& name) const;
    Math::Matrix4d GetMatrix(const std::string& name) const;

    // Shader Keywords
    void EnableKeyword(const std::string& keyword);
    void DisableKeyword(const std::string& keyword);
    bool IsKeywordEnabled(const std::string& keyword) const;
    void SetShaderKeywords(const std::vector<std::string>& keywords);
    const std::set<std::string>& GetShaderKeywords() const { return m_enabledKeywords; }

    // Render state
    Renderer::CullMode GetCullMode() const { return m_cullMode; }
    void SetCullMode(Renderer::CullMode mode) { m_cullMode = mode; }

    enum class BlendMode {
        Opaque,
        Cutout,
        Transparent,
        Additive,
        Multiply
    };

    BlendMode GetBlendMode() const { return m_blendMode; }
    void SetBlendMode(BlendMode mode) { m_blendMode = mode; }

    // Render queue
    int renderQueue = 2000;  // Geometry queue

    void SetRenderQueue(int queue) { renderQueue = queue; }
    int GetRenderQueue() const { return renderQueue; }

    // Create material instance
    std::shared_ptr<Material> CreateInstance();

    // Apply material to render pipeline
    void ApplyToPipeline(Renderer::IPipelineState* pipeline, Renderer::IDescriptorSet* descriptorSet);

    // Asset type
    std::string GetAssetType() const override { return "Material"; }

private:
    ShaderAsset* m_shader = nullptr;
    std::map<std::string, std::any> m_properties;  // Property values
    std::set<std::string> m_enabledKeywords;  // Shader Keywords
    Renderer::CullMode m_cullMode = Renderer::CullMode::Back;
    BlendMode m_blendMode = BlendMode::Opaque;
    bool m_isInstance = false;
    Material* m_parentMaterial = nullptr;  // If instance, points to parent material

    // Helper to get default value from shader property
    std::any GetDefaultValue(const ShaderAsset::Property& prop) const;
};

} // namespace Asset
} // namespace Engine
