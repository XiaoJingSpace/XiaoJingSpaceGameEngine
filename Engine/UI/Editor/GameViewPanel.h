#pragma once

#include <string>

namespace Engine {
namespace UI {

/**
 * @brief Game View Panel
 * 
 * Displays runtime game preview (similar to Unity Game View).
 * Shows the game as it would appear to the player.
 */
class GameViewPanel {
public:
    GameViewPanel();
    ~GameViewPanel() = default;
    
    /**
     * @brief Render the Game View panel
     */
    void Render();
    
    /**
     * @brief Set panel title
     */
    void SetTitle(const std::string& title) { title_ = title; }
    
    /**
     * @brief Get panel title
     */
    const std::string& GetTitle() const { return title_; }
    
    /**
     * @brief Set whether game is playing
     */
    void SetIsPlaying(bool playing) { isPlaying_ = playing; }
    
    /**
     * @brief Get viewport size (for rendering)
     */
    void GetViewportSize(int* width, int* height) const;
    
private:
    std::string title_ = "Game";
    
    bool isPlaying_ = false;
    
    // Resolution options
    struct Resolution {
        int width;
        int height;
        const char* name;
    };
    
    static const Resolution resolutions_[];
    int selectedResolution_ = 0;
    float scale_ = 1.0f;
    bool maximizeOnPlay_ = false;
    
    // Viewport
    int viewportWidth_ = 0;
    int viewportHeight_ = 0;
    
    // Performance statistics
    float fps_ = 0.0f;
    uint32_t drawCalls_ = 0;
    uint32_t triangles_ = 0;
    float frameTime_ = 0.0f;
    uint64_t memoryUsed_ = 0;  // Memory used in bytes
    uint64_t memoryTotal_ = 0; // Total memory in bytes
    
    // FPS calculation
    float fpsAccumulator_ = 0.0f;
    int fpsFrames_ = 0;
    float fpsTimer_ = 0.0f;
    static constexpr float FPS_UPDATE_INTERVAL = 0.5f; // Update FPS every 0.5 seconds
    
    // Render texture for Game View
    std::unique_ptr<Renderer::IRenderTarget> renderTarget_;
    bool renderTextureDirty_ = true;
    
    // Custom resolution
    bool useCustomResolution_ = false;
    int customWidth_ = 1920;
    int customHeight_ = 1080;
    bool lockAspectRatio_ = true;
    
    /**
     * @brief Render toolbar
     */
    void RenderToolbar();
    
    /**
     * @brief Update performance statistics
     */
    void UpdateStats();
    
    /**
     * @brief Render stats overlay
     */
    void RenderStats();
    
    /**
     * @brief Create or update render texture
     */
    void UpdateRenderTexture();
    
    /**
     * @brief Render game to texture
     */
    void RenderGameToTexture();
    
    /**
     * @brief Get current resolution width
     */
    int GetResolutionWidth() const;
    
    /**
     * @brief Get current resolution height
     */
    int GetResolutionHeight() const;
};

} // namespace UI
} // namespace Engine
