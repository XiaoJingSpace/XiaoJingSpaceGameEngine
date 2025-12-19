#include "MeshAsset.h"
#include "../../Platform/PlatformManager.h"
#include <fstream>
#include <sstream>
#include <algorithm>

namespace Engine {
namespace Asset {

MeshAsset::MeshAsset() {
}

MeshAsset::~MeshAsset() {
}

bool MeshAsset::LoadFromFile(const std::string& filePath) {
    SetPath(filePath);
    
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(filePath)) {
        return false;
    }
    
    // Detect file format from extension
    std::string ext = filePath.substr(filePath.find_last_of('.') + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == "obj") {
        return LoadOBJ(filePath);
    } else if (ext == "fbx") {
        return LoadFBX(filePath);
    } else if (ext == "gltf" || ext == "glb") {
        return LoadGLTF(filePath);
    }
    
    return false;
}

bool MeshAsset::LoadOBJ(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    
    std::vector<Math::Vector3d> tempVertices;
    std::vector<Math::Vector3d> tempNormals;
    std::vector<Math::Vector3d> tempUVs;
    
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string type;
        iss >> type;
        
        if (type == "v") {
            // Vertex
            double x, y, z;
            if (iss >> x >> y >> z) {
                tempVertices.push_back(Math::Vector3d(x, y, z));
            }
        } else if (type == "vn") {
            // Normal
            double x, y, z;
            if (iss >> x >> y >> z) {
                tempNormals.push_back(Math::Vector3d(x, y, z));
            }
        } else if (type == "vt") {
            // UV
            double u, v;
            if (iss >> u >> v) {
                tempUVs.push_back(Math::Vector3d(u, v, 0.0));
            }
        } else if (type == "f") {
            // Face
            std::string vertexStr;
            std::vector<uint32_t> faceIndices;
            
            while (iss >> vertexStr) {
                std::replace(vertexStr.begin(), vertexStr.end(), '/', ' ');
                std::istringstream vss(vertexStr);
                int vIdx, tIdx = -1, nIdx = -1;
                
                vss >> vIdx;
                if (vss >> tIdx) {
                    if (vss >> nIdx) {
                        // v/t/n format
                    }
                }
                
                if (vIdx > 0) {
                    faceIndices.push_back(static_cast<uint32_t>(vIdx - 1));
                }
            }
            
            // Triangulate face (simple fan triangulation)
            if (faceIndices.size() >= 3) {
                for (size_t i = 1; i < faceIndices.size() - 1; ++i) {
                    m_indices.push_back(faceIndices[0]);
                    m_indices.push_back(faceIndices[i]);
                    m_indices.push_back(faceIndices[i + 1]);
                }
            }
        }
    }
    
    // Copy vertices
    m_vertices = tempVertices;
    
    // Generate normals if not present
    if (tempNormals.empty()) {
        CalculateNormals();
    } else {
        // Map normals to vertices (simplified - assumes 1:1 mapping)
        m_normals.resize(m_vertices.size(), Math::Vector3d::zero);
        // TODO: Proper normal mapping based on face indices
        // For now, use first normal if available
        if (!tempNormals.empty()) {
            for (size_t i = 0; i < m_vertices.size() && i < tempNormals.size(); ++i) {
                m_normals[i] = tempNormals[i];
            }
        }
    }
    
    // Calculate tangents if needed
    CalculateTangents();
    
    // Copy UVs
    if (!tempUVs.empty()) {
        m_uvs = tempUVs;
    } else {
        m_uvs.resize(m_vertices.size(), Math::Vector3d::zero);
    }
    
    // Single submesh
    m_submeshIndices.push_back(m_indices);
    
    SetLoaded(true);
    return true;
}

bool MeshAsset::LoadFBX(const std::string& filePath) {
    // TODO: Implement FBX loading (would need FBX SDK)
    return false;
}

bool MeshAsset::LoadGLTF(const std::string& filePath) {
    // TODO: Implement GLTF loading using tinygltf library
    // This would require:
    // 1. Parse GLTF/GLB file
    // 2. Load buffers and buffer views
    // 3. Extract vertex data (positions, normals, UVs, tangents)
    // 4. Extract indices
    // 5. Handle multiple meshes and submeshes
    // 6. Handle materials and textures
    
    // For now, return false to indicate not implemented
    return false;
}

const std::vector<uint32_t>& MeshAsset::GetSubmeshIndices(size_t submeshIndex) const {
    if (submeshIndex < m_submeshIndices.size()) {
        return m_submeshIndices[submeshIndex];
    }
    static const std::vector<uint32_t> empty;
    return empty;
}

void MeshAsset::CalculateNormals() {
    m_normals.clear();
    m_normals.resize(m_vertices.size(), Math::Vector3d::zero);
    
    // Calculate face normals and accumulate to vertex normals
    for (size_t i = 0; i < m_indices.size(); i += 3) {
        if (i + 2 >= m_indices.size()) {
            break;
        }
        
        uint32_t i0 = m_indices[i];
        uint32_t i1 = m_indices[i + 1];
        uint32_t i2 = m_indices[i + 2];
        
        if (i0 >= m_vertices.size() || i1 >= m_vertices.size() || i2 >= m_vertices.size()) {
            continue;
        }
        
        Math::Vector3d v0 = m_vertices[i0];
        Math::Vector3d v1 = m_vertices[i1];
        Math::Vector3d v2 = m_vertices[i2];
        
        // Calculate face normal
        Math::Vector3d edge1 = v1 - v0;
        Math::Vector3d edge2 = v2 - v0;
        Math::Vector3d faceNormal = Math::Vector3d::cross(edge1, edge2);
        double area = faceNormal.magnitude();
        
        if (area > 1e-9) {
            faceNormal = faceNormal / area;  // Normalize
            
            // Accumulate to vertex normals
            m_normals[i0] = m_normals[i0] + faceNormal;
            m_normals[i1] = m_normals[i1] + faceNormal;
            m_normals[i2] = m_normals[i2] + faceNormal;
        }
    }
    
    // Normalize vertex normals
    for (size_t i = 0; i < m_normals.size(); ++i) {
        double mag = m_normals[i].magnitude();
        if (mag > 1e-9) {
            m_normals[i] = m_normals[i] / mag;
        } else {
            m_normals[i] = Math::Vector3d::up;  // Default to up if no normal
        }
    }
}

void MeshAsset::CalculateTangents() {
    m_tangents.clear();
    m_tangents.resize(m_vertices.size(), Math::Vector3d::zero);
    
    // Ensure we have UVs
    if (m_uvs.size() != m_vertices.size()) {
        m_uvs.resize(m_vertices.size(), Math::Vector3d::zero);
    }
    
    // Calculate tangents using Mikkelsen's method (simplified)
    for (size_t i = 0; i < m_indices.size(); i += 3) {
        if (i + 2 >= m_indices.size()) {
            break;
        }
        
        uint32_t i0 = m_indices[i];
        uint32_t i1 = m_indices[i + 1];
        uint32_t i2 = m_indices[i + 2];
        
        if (i0 >= m_vertices.size() || i1 >= m_vertices.size() || i2 >= m_vertices.size()) {
            continue;
        }
        
        Math::Vector3d v0 = m_vertices[i0];
        Math::Vector3d v1 = m_vertices[i1];
        Math::Vector3d v2 = m_vertices[i2];
        
        Math::Vector3d uv0(m_uvs[i0].x, m_uvs[i0].y, 0.0);
        Math::Vector3d uv1(m_uvs[i1].x, m_uvs[i1].y, 0.0);
        Math::Vector3d uv2(m_uvs[i2].x, m_uvs[i2].y, 0.0);
        
        // Calculate edges
        Math::Vector3d edge1 = v1 - v0;
        Math::Vector3d edge2 = v2 - v0;
        Math::Vector3d deltaUV1 = uv1 - uv0;
        Math::Vector3d deltaUV2 = uv2 - uv0;
        
        // Calculate tangent
        double f = 1.0 / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
        
        if (std::isfinite(f)) {
            Math::Vector3d tangent;
            tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
            tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
            tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);
            
            // Accumulate to vertex tangents
            m_tangents[i0] = m_tangents[i0] + tangent;
            m_tangents[i1] = m_tangents[i1] + tangent;
            m_tangents[i2] = m_tangents[i2] + tangent;
        }
    }
    
    // Normalize and orthogonalize tangents
    for (size_t i = 0; i < m_tangents.size(); ++i) {
        if (i >= m_normals.size()) {
            break;
        }
        
        Math::Vector3d& tangent = m_tangents[i];
        Math::Vector3d normal = m_normals[i];
        
        // Gram-Schmidt orthogonalization
        double dot = Math::Vector3d::dot(tangent, normal);
        tangent = tangent - normal * dot;
        
        // Normalize
        double mag = tangent.magnitude();
        if (mag > 1e-9) {
            tangent = tangent / mag;
        } else {
            // Generate default tangent if needed
            Math::Vector3d up = Math::Vector3d::up;
            if (std::abs(Math::Vector3d::dot(normal, up)) > 0.9) {
                up = Math::Vector3d::forward;
            }
            tangent = Math::Vector3d::cross(normal, up).normalized();
        }
    }
}

void MeshAsset::Optimize() {
    // TODO: Implement mesh optimization
    // This would include:
    // 1. Merge duplicate vertices (based on position, normal, UV)
    // 2. Remove unused vertices
    // 3. Optimize index buffer (cache-friendly ordering)
    // 4. Remove degenerate triangles
    
    // For now, this is a placeholder
    // Full implementation would use a hash map to find duplicate vertices
}

} // namespace Asset
} // namespace Engine
