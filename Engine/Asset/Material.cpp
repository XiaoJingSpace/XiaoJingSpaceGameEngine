#include "Material.h"
#include "../Application/Application.h"
#include <stdexcept>

namespace Engine {
namespace Asset {

Material::Material() {
}

Material::Material(ShaderAsset* shader) : m_shader(shader) {
    if (m_shader) {
        // Initialize properties with default values from shader
        for (const auto& prop : m_shader->GetProperties()) {
            m_properties[prop.name] = GetDefaultValue(prop);
        }
    }
}

Material::Material(const Material& other) {
    m_shader = other.m_shader;
    m_properties = other.m_properties;
    m_enabledKeywords = other.m_enabledKeywords;
    m_cullMode = other.m_cullMode;
    m_blendMode = other.m_blendMode;
    m_isInstance = true;
    m_parentMaterial = const_cast<Material*>(&other);
    renderQueue = other.renderQueue;
}

Material::~Material() {
}

void Material::setShader(ShaderAsset* shader) {
    m_shader = shader;
    if (m_shader) {
        // Initialize properties with default values from shader
        for (const auto& prop : m_shader->GetProperties()) {
            if (m_properties.find(prop.name) == m_properties.end()) {
                m_properties[prop.name] = GetDefaultValue(prop);
            }
        }
    }
}

bool Material::HasProperty(const std::string& propertyName) const {
    if (!m_shader) return false;

    // Check if property exists in shader
    for (const auto& prop : m_shader->GetProperties()) {
        if (prop.name == propertyName) {
            return true;
        }
    }

    return false;
}

void Material::SetFloat(const std::string& name, float value) {
    if (!HasProperty(name)) {
        return;  // Property doesn't exist
    }
    m_properties[name] = value;
}

void Material::SetInt(const std::string& name, int value) {
    if (!HasProperty(name)) {
        return;
    }
    m_properties[name] = value;
}

void Material::SetVector(const std::string& name, const Math::Vector3d& value) {
    if (!HasProperty(name)) {
        return;
    }
    m_properties[name] = value;
}

void Material::SetVector4(const std::string& name, float x, float y, float z, float w) {
    if (!HasProperty(name)) {
        return;
    }
    // Store as Vector4d (using w component)
    Math::Vector3d vec(x, y, z);
    m_properties[name] = vec;  // TODO: Use proper Vector4d type
}

void Material::SetColor(const std::string& name, const Color& value) {
    if (!HasProperty(name)) {
        return;
    }
    m_properties[name] = value;
}

void Material::SetTexture(const std::string& name, TextureAsset* texture) {
    if (!HasProperty(name)) {
        return;
    }
    m_properties[name] = texture;
}

void Material::SetMatrix(const std::string& name, const Math::Matrix4d& value) {
    if (!HasProperty(name)) {
        return;
    }
    m_properties[name] = value;
}

float Material::GetFloat(const std::string& name) const {
    auto it = m_properties.find(name);
    if (it != m_properties.end()) {
        try {
            return std::any_cast<float>(it->second);
        } catch (...) {
        }
    }
    return 0.0f;
}

int Material::GetInt(const std::string& name) const {
    auto it = m_properties.find(name);
    if (it != m_properties.end()) {
        try {
            return std::any_cast<int>(it->second);
        } catch (...) {
        }
    }
    return 0;
}

Math::Vector3d Material::GetVector(const std::string& name) const {
    auto it = m_properties.find(name);
    if (it != m_properties.end()) {
        try {
            return std::any_cast<Math::Vector3d>(it->second);
        } catch (...) {
        }
    }
    return Math::Vector3d::zero;
}

Color Material::GetColor(const std::string& name) const {
    auto it = m_properties.find(name);
    if (it != m_properties.end()) {
        try {
            return std::any_cast<Color>(it->second);
        } catch (...) {
        }
    }
    return Color();
}

TextureAsset* Material::GetTexture(const std::string& name) const {
    auto it = m_properties.find(name);
    if (it != m_properties.end()) {
        try {
            return std::any_cast<TextureAsset*>(it->second);
        } catch (...) {
        }
    }
    return nullptr;
}

Math::Matrix4d Material::GetMatrix(const std::string& name) const {
    auto it = m_properties.find(name);
    if (it != m_properties.end()) {
        try {
            return std::any_cast<Math::Matrix4d>(it->second);
        } catch (...) {
        }
    }
    return Math::Matrix4d::identity();
}

void Material::EnableKeyword(const std::string& keyword) {
    m_enabledKeywords.insert(keyword);
}

void Material::DisableKeyword(const std::string& keyword) {
    m_enabledKeywords.erase(keyword);
}

bool Material::IsKeywordEnabled(const std::string& keyword) const {
    return m_enabledKeywords.find(keyword) != m_enabledKeywords.end();
}

void Material::SetShaderKeywords(const std::vector<std::string>& keywords) {
    m_enabledKeywords.clear();
    for (const auto& keyword : keywords) {
        m_enabledKeywords.insert(keyword);
    }
}

std::shared_ptr<Material> Material::CreateInstance() {
    return std::make_shared<Material>(*this);
}

void Material::ApplyToPipeline(Renderer::IPipelineState* pipeline, Renderer::IDescriptorSet* descriptorSet) {
    if (!m_shader || !pipeline || !descriptorSet) {
        return;
    }

    // TODO: Apply material properties to pipeline and descriptor set
    // This requires:
    // 1. Get shader variant based on keywords
    // 2. Set uniform buffers with property values
    // 3. Bind textures to descriptor set
    // 4. Set render state (cull mode, blend mode, etc.)
}

std::any Material::GetDefaultValue(const ShaderAsset::Property& prop) const {
    switch (prop.type) {
        case ShaderAsset::PropertyType::Float:
            return std::any_cast<float>(prop.defaultValue);
        case ShaderAsset::PropertyType::Int:
            return std::any_cast<int>(prop.defaultValue);
        case ShaderAsset::PropertyType::Color:
            return std::any_cast<Color>(prop.defaultValue);
        case ShaderAsset::PropertyType::Vector:
            return std::any_cast<Math::Vector3d>(prop.defaultValue);
        case ShaderAsset::PropertyType::Texture2D:
        case ShaderAsset::PropertyType::Texture3D:
        case ShaderAsset::PropertyType::TextureCube:
        case ShaderAsset::PropertyType::Texture2DArray:
            return static_cast<TextureAsset*>(nullptr);
        default:
            return std::any();
    }
}

} // namespace Asset
} // namespace Engine
