#pragma once

#include "MeshAsset.h"
#include <string>
#include <memory>

namespace Engine {
namespace Asset {

/**
 * @brief Model Import Settings
 */
struct ModelImportSettings {
    // Scale factor
    double scaleFactor = 1.0;
    
    // Generate normals if missing
    bool generateNormals = true;
    
    // Generate tangents if missing
    bool generateTangents = true;
    
    // Optimize mesh (merge duplicate vertices, etc.)
    bool optimizeMesh = true;
    
    // Flip UVs vertically (for some formats)
    bool flipUVs = false;
    
    // Import materials
    bool importMaterials = true;
    
    // Import animations (for formats that support it)
    bool importAnimations = false;
    
    // Default constructor
    ModelImportSettings() = default;
};

/**
 * @brief Model Importer
 * 
 * Imports 3D models from various formats.
 * Supported formats:
 * - OBJ (Wavefront OBJ) - Full support
 * - FBX - Requires FBX SDK (placeholder)
 * - GLTF/GLB - Requires tinygltf library (placeholder)
 */
class ModelImporter {
public:
    /**
     * @brief Import result
     */
    struct ImportResult {
        bool success = false;
        std::string errorMessage;
        std::unique_ptr<MeshAsset> mesh;
        
        ImportResult() = default;
        ImportResult(bool s, const std::string& msg = "")
            : success(s), errorMessage(msg) {}
    };
    
    /**
     * @brief Import model from file
     * @param filePath Path to model file
     * @param settings Import settings
     * @return Import result
     */
    static ImportResult ImportFromFile(const std::string& filePath,
                                      const ModelImportSettings& settings = ModelImportSettings());
    
    /**
     * @brief Import model from memory
     * @param data Model data
     * @param size Data size
     * @param format File format (e.g., "obj", "fbx", "gltf")
     * @param settings Import settings
     * @return Import result
     */
    static ImportResult ImportFromMemory(const void* data, size_t size, const std::string& format,
                                        const ModelImportSettings& settings = ModelImportSettings());
    
    /**
     * @brief Detect file format from extension
     * @param filePath File path
     * @return Format string (e.g., "obj", "fbx", "gltf")
     */
    static std::string DetectFormat(const std::string& filePath);
    
    /**
     * @brief Check if format is supported
     * @param format Format string
     * @return true if supported
     */
    static bool IsFormatSupported(const std::string& format);

private:
    // Import OBJ format
    static ImportResult ImportOBJ(const std::string& filePath, const ModelImportSettings& settings);
    
    // Import OBJ from memory
    static ImportResult ImportOBJFromMemory(const void* data, size_t size, const ModelImportSettings& settings);
    
    // Import FBX format (placeholder - requires FBX SDK)
    static ImportResult ImportFBX(const std::string& filePath, const ModelImportSettings& settings);
    
    // Import GLTF format (placeholder - requires tinygltf)
    static ImportResult ImportGLTF(const std::string& filePath, const ModelImportSettings& settings);
    
    // Apply import settings to mesh
    static void ApplyImportSettings(MeshAsset& mesh, const ModelImportSettings& settings);
};

} // namespace Asset
} // namespace Engine
