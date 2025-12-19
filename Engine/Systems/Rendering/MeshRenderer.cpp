#include "MeshRenderer.h"
#include "../../Asset/MeshAsset.h"
#include "../../Asset/Material.h"
#include "../../Core/GameObject/GameObject.h"

namespace Engine {
namespace Systems {
namespace Rendering {

MeshRenderer::MeshRenderer() {
}

MeshRenderer::~MeshRenderer() {
    OnDestroy();
}

void MeshRenderer::SetMesh(Asset::MeshAsset* mesh) {
    m_mesh = mesh;
}

void MeshRenderer::SetMaterial(Asset::Material* material) {
    m_material = material;
    if (!m_materials.empty()) {
        m_materials[0] = material;
    } else {
        m_materials.push_back(material);
    }
}

void MeshRenderer::SetMaterials(const std::vector<Asset::Material*>& materials) {
    m_materials = materials;
    if (!m_materials.empty()) {
        m_material = m_materials[0];
    }
}

void MeshRenderer::OnCreate() {
    Core::Component::OnCreate();
}

void MeshRenderer::OnDestroy() {
    m_mesh = nullptr;
    m_material = nullptr;
    m_materials.clear();
    Core::Component::OnDestroy();
}

} // namespace Rendering
} // namespace Systems
} // namespace Engine
