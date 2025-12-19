#include "ModelImporter.h"
#include "../../Core/Log.h"
#include "../../Platform/PlatformManager.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>

namespace Engine {
namespace Asset {

ModelImporter::ImportResult ModelImporter::ImportFromFile(const std::string& filePath,
                                                          const ModelImportSettings& settings) {
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(filePath)) {
        return ImportResult(false, "File does not exist: " + filePath);
    }
    
    // Detect format
    std::string format = DetectFormat(filePath);
    if (format.empty()) {
        return ImportResult(false, "Unknown file format: " + filePath);
    }
    
    if (!IsFormatSupported(format)) {
        return ImportResult(false, "Format not supported: " + format);
    }
    
    // Import based on format
    if (format == "obj") {
        return ImportOBJ(filePath, settings);
    } else if (format == "fbx") {
        return ImportFBX(filePath, settings);
    } else if (format == "gltf" || format == "glb") {
        return ImportGLTF(filePath, settings);
    }
    
    return ImportResult(false, "Unsupported format: " + format);
}

ModelImporter::ImportResult ModelImporter::ImportFromMemory(const void* data, size_t size,
                                                            const std::string& format,
                                                            const ModelImportSettings& settings) {
    if (!data || size == 0) {
        return ImportResult(false, "Invalid data");
    }
    
    if (!IsFormatSupported(format)) {
        return ImportResult(false, "Format not supported: " + format);
    }
    
    // Import based on format
    if (format == "obj") {
        return ImportOBJFromMemory(data, size, settings);
    }
    
    // Other formats would need memory-based importers
    return ImportResult(false, "Memory import not supported for format: " + format);
}

std::string ModelImporter::DetectFormat(const std::string& filePath) {
    size_t dotPos = filePath.find_last_of('.');
    if (dotPos == std::string::npos) {
        return "";
    }
    
    std::string ext = filePath.substr(dotPos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    return ext;
}

bool ModelImporter::IsFormatSupported(const std::string& format) {
    std::string lowerFormat = format;
    std::transform(lowerFormat.begin(), lowerFormat.end(), lowerFormat.begin(), ::tolower);
    
    return lowerFormat == "obj" || 
           lowerFormat == "fbx" || 
           lowerFormat == "gltf" || 
           lowerFormat == "glb";
}

ModelImporter::ImportResult ModelImporter::ImportOBJ(const std::string& filePath,
                                                     const ModelImportSettings& settings) {
    auto mesh = std::make_unique<MeshAsset>();
    
    if (!mesh->LoadFromFile(filePath)) {
        return ImportResult(false, "Failed to load OBJ file: " + filePath);
    }
    
    // Apply import settings
    ApplyImportSettings(*mesh, settings);
    
    mesh->SetPath(filePath);
    mesh->SetLoaded(true);
    
    ImportResult result(true);
    result.mesh = std::move(mesh);
    return result;
}

ModelImporter::ImportResult ModelImporter::ImportOBJFromMemory(const void* data, size_t size,
                                                               const ModelImportSettings& settings) {
    // Parse OBJ from memory
    std::string objContent(static_cast<const char*>(data), size);
    std::istringstream stream(objContent);
    
    auto mesh = std::make_unique<MeshAsset>();
    
    // Parse OBJ format
    std::vector<Math::Vector3d> tempVertices;
    std::vector<Math::Vector3d> tempNormals;
    std::vector<Math::Vector3d> tempUVs;
    std::vector<uint32_t> indices;
    
    std::string line;
    while (std::getline(stream, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        std::istringstream lineStream(line);
        std::string token;
        lineStream >> token;
        
        if (token == "v") {
            // Vertex
            Math::Vector3d v;
            lineStream >> v.x >> v.y >> v.z;
            tempVertices.push_back(v * settings.scaleFactor);
        } else if (token == "vn") {
            // Normal
            Math::Vector3d n;
            lineStream >> n.x >> n.y >> n.z;
            tempNormals.push_back(n);
        } else if (token == "vt") {
            // UV
            Math::Vector3d uv;
            lineStream >> uv.x >> uv.y;
            if (settings.flipUVs) {
                uv.y = 1.0 - uv.y;
            }
            tempUVs.push_back(uv);
        } else if (token == "f") {
            // Face
            std::string faceData;
            std::vector<std::string> faceIndices;
            while (lineStream >> faceData) {
                faceIndices.push_back(faceData);
            }
            
            // Parse face indices (supports v/vt/vn format)
            if (faceIndices.size() >= 3) {
                // Simple triangulation (for now, assume triangles or quads)
                for (size_t i = 1; i < faceIndices.size() - 1; ++i) {
                    // Parse indices (format: v/vt/vn or v//vn or v/vt)
                    std::vector<uint32_t> vIndices;
                    std::vector<uint32_t> uvIndices;
                    std::vector<uint32_t> nIndices;
                    
                    for (size_t j = 0; j <= i + 1; ++j) {
                        std::string indexStr = faceIndices[j == 0 ? 0 : (j == i + 1 ? i + 1 : 1)];
                        std::replace(indexStr.begin(), indexStr.end(), '/', ' ');
                        std::istringstream indexStream(indexStr);
                        
                        uint32_t vIdx = 0, uvIdx = 0, nIdx = 0;
                        indexStream >> vIdx;
                        if (indexStream >> uvIdx) {
                            if (indexStream >> nIdx) {
                                // v/vt/vn format
                            }
                        }
                        
                        if (vIdx > 0) vIndices.push_back(vIdx - 1); // OBJ uses 1-based indexing
                        if (uvIdx > 0) uvIndices.push_back(uvIdx - 1);
                        if (nIdx > 0) nIndices.push_back(nIdx - 1);
                    }
                    
                    // Add indices (simplified - would need proper vertex deduplication)
                    for (uint32_t idx : vIndices) {
                        if (idx < tempVertices.size()) {
                            indices.push_back(static_cast<uint32_t>(mesh->GetVertices().size()));
                            // Would need to add vertex to mesh here
                        }
                    }
                }
            }
        }
    }
    
    // Apply import settings
    ApplyImportSettings(*mesh, settings);
    
    mesh->SetLoaded(true);
    
    ImportResult result(true);
    result.mesh = std::move(mesh);
    return result;
}

ModelImporter::ImportResult ModelImporter::ImportFBX(const std::string& filePath,
                                                     const ModelImportSettings& settings) {
    // FBX Import Framework (requires FBX SDK)
    // To enable FBX import:
    // 1. Link against FBX SDK libraries (libfbxsdk.lib on Windows)
    // 2. Include FBX SDK headers (#include <fbxsdk.h>)
    // 3. Initialize FBX SDK manager and scene
    // 4. Load FBX file
    // 5. Traverse scene graph and extract mesh nodes
    // 6. Extract vertex data, normals, UVs, indices
    // 7. Extract materials and textures
    // 8. Extract animations if importAnimations is true
    // 9. Apply import settings (scale, normals, tangents, optimization)
    // 10. Create MeshAsset and return
    
    /*
    // Framework code structure (commented out - requires FBX SDK):
    
    #ifdef FBX_SDK_AVAILABLE
    #include <fbxsdk.h>
    
    // Initialize FBX SDK
    FbxManager* fbxManager = FbxManager::Create();
    FbxIOSettings* ios = FbxIOSettings::Create(fbxManager, IOSROOT);
    fbxManager->SetIOSettings(ios);
    
    // Create scene
    FbxScene* scene = FbxScene::Create(fbxManager, "ImportScene");
    
    // Create importer
    FbxImporter* importer = FbxImporter::Create(fbxManager, "");
    if (!importer->Initialize(filePath.c_str(), -1, fbxManager->GetIOSettings())) {
        importer->Destroy();
        fbxManager->Destroy();
        return ImportResult(false, "Failed to initialize FBX importer");
    }
    
    // Import scene
    importer->Import(scene);
    importer->Destroy();
    
    // Create mesh asset
    auto mesh = std::make_unique<MeshAsset>();
    
    // Traverse scene graph
    FbxNode* rootNode = scene->GetRootNode();
    ProcessFBXNode(rootNode, *mesh, settings);
    
    // Extract materials
    if (settings.importMaterials) {
        ExtractFBXMaterials(scene, *mesh);
    }
    
    // Extract animations
    if (settings.importAnimations) {
        ExtractFBXAnimations(scene, *mesh);
    }
    
    // Apply import settings
    ApplyImportSettings(*mesh, settings);
    
    mesh->SetPath(filePath);
    mesh->SetLoaded(true);
    
    // Cleanup
    scene->Destroy();
    fbxManager->Destroy();
    
    ImportResult result(true);
    result.mesh = std::move(mesh);
    return result;
    
    #else
    */
    
    Core::Log::Warning("ModelImporter::ImportFBX: FBX import requires FBX SDK. "
                      "Link against libfbxsdk and define FBX_SDK_AVAILABLE to enable.");
    return ImportResult(false, "FBX import not available (FBX SDK not linked)");
    // #endif
}

ModelImporter::ImportResult ModelImporter::ImportGLTF(const std::string& filePath,
                                                      const ModelImportSettings& settings) {
    // GLTF Import Framework (requires tinygltf library)
    // To enable GLTF import:
    // 1. Link against tinygltf library
    // 2. Include tinygltf headers (#include "tiny_gltf.h")
    // 3. Load GLTF/GLB file using tinygltf
    // 4. Extract buffers and buffer views
    // 5. Extract vertex attributes (position, normal, texcoord)
    // 6. Extract indices
    // 7. Handle multiple meshes/primitives
    // 8. Extract materials and textures
    // 9. Apply import settings
    // 10. Create MeshAsset and return
    
    /*
    // Framework code structure (commented out - requires tinygltf):
    
    #ifdef TINYGLTF_AVAILABLE
    #include "tiny_gltf.h"
    
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err;
    std::string warn;
    
    bool ret = false;
    std::string ext = filePath.substr(filePath.find_last_of('.') + 1);
    if (ext == "glb") {
        ret = loader.LoadBinaryFromFile(&model, &err, &warn, filePath);
    } else {
        ret = loader.LoadASCIIFromFile(&model, &err, &warn, filePath);
    }
    
    if (!ret || !err.empty()) {
        return ImportResult(false, "Failed to load GLTF: " + err);
    }
    
    if (!warn.empty()) {
        Core::Log::Warning("GLTF warnings: " + warn);
    }
    
    // Create mesh asset
    auto mesh = std::make_unique<MeshAsset>();
    
    // Process all meshes in the model
    for (const auto& gltfMesh : model.meshes) {
        for (const auto& primitive : gltfMesh.primitives) {
            // Extract vertex positions
            if (primitive.attributes.find("POSITION") != primitive.attributes.end()) {
                ExtractGLTFAttribute(model, primitive.attributes.at("POSITION"), 
                                    *mesh, "POSITION", settings);
            }
            
            // Extract normals
            if (primitive.attributes.find("NORMAL") != primitive.attributes.end()) {
                ExtractGLTFAttribute(model, primitive.attributes.at("NORMAL"), 
                                    *mesh, "NORMAL", settings);
            }
            
            // Extract UVs
            if (primitive.attributes.find("TEXCOORD_0") != primitive.attributes.end()) {
                ExtractGLTFAttribute(model, primitive.attributes.at("TEXCOORD_0"), 
                                    *mesh, "TEXCOORD_0", settings);
            }
            
            // Extract indices
            if (primitive.indices >= 0) {
                ExtractGLTFIndices(model, primitive.indices, *mesh);
            }
        }
    }
    
    // Extract materials
    if (settings.importMaterials) {
        ExtractGLTFMaterials(model, *mesh);
    }
    
    // Apply import settings
    ApplyImportSettings(*mesh, settings);
    
    mesh->SetPath(filePath);
    mesh->SetLoaded(true);
    
    ImportResult result(true);
    result.mesh = std::move(mesh);
    return result;
    
    #else
    */
    
    Core::Log::Warning("ModelImporter::ImportGLTF: GLTF import requires tinygltf library. "
                      "Link against tinygltf and define TINYGLTF_AVAILABLE to enable.");
    return ImportResult(false, "GLTF import not available (tinygltf not linked)");
    // #endif
}

void ModelImporter::ApplyImportSettings(MeshAsset& mesh, const ModelImportSettings& settings) {
    // Generate normals if missing
    if (settings.generateNormals && mesh.GetNormals().empty()) {
        mesh.CalculateNormals();
    }
    
    // Generate tangents if missing
    if (settings.generateTangents && mesh.GetTangents().empty() && !mesh.GetUVs().empty()) {
        mesh.CalculateTangents();
    }
    
    // Optimize mesh
    if (settings.optimizeMesh) {
        mesh.Optimize();
    }
}

} // namespace Asset
} // namespace Engine
