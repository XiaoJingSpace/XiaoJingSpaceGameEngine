#pragma once

#include "../../Core/Component/Component.h"
#include <vector>
#include <memory>

namespace Engine {
namespace Asset {
    class MeshAsset;
    class Material;
}

namespace Systems {
namespace Rendering {

/**
 * @brief Mesh Renderer Component
 * 
 * Unity-style MeshRenderer component
 */
class MeshRenderer : public Core::Component {
public:
    MeshRenderer();
    ~MeshRenderer() override;
    
    /**
     * @brief Set mesh asset
     */
    void SetMesh(Asset::MeshAsset* mesh);
    
    /**
     * @brief Get mesh asset
     */
    Asset::MeshAsset* GetMesh() const { return m_mesh; }
    
    /**
     * @brief Set material
     */
    void SetMaterial(Asset::Material* material);
    
    /**
     * @brief Get material
     */
    Asset::Material* GetMaterial() const { return m_material; }
    
    /**
     * @brief Set materials (for submeshes)
     */
    void SetMaterials(const std::vector<Asset::Material*>& materials);
    
    /**
     * @brief Get materials
     */
    const std::vector<Asset::Material*>& GetMaterials() const { return m_materials; }
    
    /**
     * @brief Set enabled
     */
    void SetEnabled(bool enabled) { m_enabled = enabled; }
    
    /**
     * @brief Get enabled
     */
    bool GetEnabled() const { return m_enabled; }

protected:
    void OnCreate() override;
    void OnDestroy() override;

private:
    Asset::MeshAsset* m_mesh = nullptr;
    Asset::Material* m_material = nullptr;
    std::vector<Asset::Material*> m_materials;
    bool m_enabled = true;
};

} // namespace Rendering
} // namespace Systems
} // namespace Engine
