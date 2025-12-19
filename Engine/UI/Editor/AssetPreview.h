#pragma once

#include <string>
#include <memory>

// Forward declarations
struct ImVec2;

namespace Engine {
namespace Asset {
    class TextureAsset;
    class MeshAsset;
    class AudioClip;
}

namespace UI {

/**
 * @brief Asset Preview System
 * 
 * Provides preview functionality for various asset types:
 * - Texture preview (2D images)
 * - Mesh preview (3D model preview)
 * - Audio clip preview (waveform, info)
 * - Prefab preview (hierarchy view)
 */
class AssetPreview {
public:
    AssetPreview();
    ~AssetPreview();
    
    /**
     * @brief Render texture preview
     * @param texture Texture asset to preview
     * @param size Preview size
     * @param showInfo Show texture info (width, height, format)
     */
    void RenderTexturePreview(Asset::TextureAsset* texture, const ImVec2& size, bool showInfo = true);
    
    /**
     * @brief Render mesh preview
     * @param mesh Mesh asset to preview
     * @param size Preview size
     * @param showInfo Show mesh info (vertex count, triangle count)
     */
    void RenderMeshPreview(Asset::MeshAsset* mesh, const ImVec2& size, bool showInfo = true);
    
    /**
     * @brief Render audio clip preview
     * @param audioClip Audio clip to preview
     * @param size Preview size
     * @param showInfo Show audio info (duration, sample rate, channels)
     */
    void RenderAudioPreview(Asset::AudioClip* audioClip, const ImVec2& size, bool showInfo = true);
    
    /**
     * @brief Render 3D model preview (with rotation and zoom controls)
     * @param mesh Mesh asset to preview
     * @param size Preview size
     * @param showInfo Show mesh info
     */
    void Render3DModelPreview(Asset::MeshAsset* mesh, const ImVec2& size, bool showInfo = true);
    
    /**
     * @brief Render animation preview (with playback controls)
     * @param animationPath Path to animation asset
     * @param size Preview size
     */
    void RenderAnimationPreview(const std::string& animationPath, const ImVec2& size);
    
    /**
     * @brief Render material preview (real-time rendering)
     * @param materialPath Path to material asset
     * @param size Preview size
     */
    void RenderMaterialPreview(const std::string& materialPath, const ImVec2& size);
    
    /**
     * @brief Render shader preview (real-time rendering)
     * @param shaderPath Path to shader asset
     * @param size Preview size
     */
    void RenderShaderPreview(const std::string& shaderPath, const ImVec2& size);
    
    /**
     * @brief Render font preview
     * @param fontPath Path to font asset
     * @param size Preview size
     */
    void RenderFontPreview(const std::string& fontPath, const ImVec2& size);
    
    /**
     * @brief Render prefab preview
     * @param prefabPath Path to prefab asset
     * @param size Preview size
     */
    void RenderPrefabPreview(const std::string& prefabPath, const ImVec2& size);
    
    /**
     * @brief Render scene preview
     * @param scenePath Path to scene asset
     * @param size Preview size
     */
    void RenderScenePreview(const std::string& scenePath, const ImVec2& size);
    
    /**
     * @brief Render generic asset preview based on file path
     * @param filePath Path to asset file
     * @param size Preview size
     */
    void RenderAssetPreview(const std::string& filePath, const ImVec2& size);
    
    /**
     * @brief Get preview size for a given asset type
     * @param filePath Path to asset file
     * @return Recommended preview size
     */
    static ImVec2 GetPreviewSize(const std::string& filePath);
    
    /**
     * @brief Check if asset type supports preview
     * @param filePath Path to asset file
     * @return true if preview is supported
     */
    static bool SupportsPreview(const std::string& filePath);
    
private:
    // Mesh preview state
    float meshPreviewRotationX_ = 0.0f;
    float meshPreviewRotationY_ = 0.0f;
    float meshPreviewZoom_ = 1.0f;
    bool meshPreviewAutoRotate_ = false;
    
    // Animation preview state
    float animationPreviewTime_ = 0.0f;
    bool animationPreviewPlaying_ = false;
    float animationPreviewSpeed_ = 1.0f;
    
    // Material/Shader preview state
    float materialPreviewRotationX_ = 30.0f;
    float materialPreviewRotationY_ = 45.0f;
    float materialPreviewZoom_ = 1.0f;
    
    /**
     * @brief Render texture info overlay
     */
    void RenderTextureInfo(Asset::TextureAsset* texture);
    
    /**
     * @brief Render mesh info overlay
     */
    void RenderMeshInfo(Asset::MeshAsset* mesh);
    
    /**
     * @brief Render audio info overlay
     */
    void RenderAudioInfo(Asset::AudioClip* audioClip);
    
    /**
     * @brief Render waveform visualization
     */
    void RenderWaveform(Asset::AudioClip* audioClip, const ImVec2& size);
};

} // namespace UI
} // namespace Engine
