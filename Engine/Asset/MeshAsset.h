#pragma once

#include "Asset.h"
#include "../../Core/Math/Vector3d.h"
#include <vector>
#include <cstdint>

namespace Engine {
namespace Asset {

/**
 * @brief Mesh Asset
 * 
 * Unity-style Mesh resource
 */
class MeshAsset : public Asset {
public:
    MeshAsset();
    ~MeshAsset() override;
    
    /**
     * @brief Load mesh from file
     */
    bool LoadFromFile(const std::string& filePath);
    
    /**
     * @brief Get vertices
     */
    const std::vector<Math::Vector3d>& GetVertices() const { return m_vertices; }
    
    /**
     * @brief Get normals
     */
    const std::vector<Math::Vector3d>& GetNormals() const { return m_normals; }
    
    /**
     * @brief Get UVs
     */
    const std::vector<Math::Vector3d>& GetUVs() const { return m_uvs; }
    
    /**
     * @brief Get tangents
     */
    const std::vector<Math::Vector3d>& GetTangents() const { return m_tangents; }
    
    /**
     * @brief Get indices
     */
    const std::vector<uint32_t>& GetIndices() const { return m_indices; }
    
    /**
     * @brief Get vertex count
     */
    size_t GetVertexCount() const { return m_vertices.size(); }
    
    /**
     * @brief Get index count
     */
    size_t GetIndexCount() const { return m_indices.size(); }
    
    /**
     * @brief Get submesh count
     */
    size_t GetSubmeshCount() const { return m_submeshIndices.size(); }
    
    /**
     * @brief Get submesh indices
     */
    const std::vector<uint32_t>& GetSubmeshIndices(size_t submeshIndex) const;
    
    /**
     * @brief Calculate normals from faces
     */
    void CalculateNormals();
    
    /**
     * @brief Calculate tangents from UVs and normals
     */
    void CalculateTangents();
    
    /**
     * @brief Optimize mesh (merge duplicate vertices, etc.)
     */
    void Optimize();
    
    /**
     * @brief Asset type
     */
    std::string GetAssetType() const override { return "Mesh"; }

private:
    std::vector<Math::Vector3d> m_vertices;
    std::vector<Math::Vector3d> m_normals;
    std::vector<Math::Vector3d> m_uvs;
    std::vector<Math::Vector3d> m_tangents;
    std::vector<uint32_t> m_indices;
    std::vector<std::vector<uint32_t>> m_submeshIndices;
    
    bool LoadOBJ(const std::string& filePath);
    bool LoadFBX(const std::string& filePath);
    bool LoadGLTF(const std::string& filePath);
};

} // namespace Asset
} // namespace Engine
