#pragma once

#include "../../../Renderer/RenderAPI.h"
#include <string>

namespace Engine {
namespace Systems {
namespace Rendering {
namespace PostProcessing {

/**
 * @brief Base class for post-processing effects
 */
class PostProcessEffect {
public:
    PostProcessEffect(const std::string& name);
    virtual ~PostProcessEffect() = default;
    
    /**
     * @brief Get effect name
     */
    const std::string& GetName() const { return name_; }
    
    /**
     * @brief Set enabled
     */
    void SetEnabled(bool enabled) { enabled_ = enabled; }
    
    /**
     * @brief Get enabled
     */
    bool GetEnabled() const { return enabled_; }
    
    /**
     * @brief Render effect
     * @param source Source render target
     * @param destination Destination render target
     * @param commandBuffer Command buffer for rendering
     */
    virtual void Render(Renderer::IRenderTarget* source, Renderer::IRenderTarget* destination, 
                       Renderer::ICommandBuffer* commandBuffer) = 0;

protected:
    std::string name_;
    bool enabled_ = true;
};

/**
 * @brief Bloom effect
 */
class BloomEffect : public PostProcessEffect {
public:
    BloomEffect();
    ~BloomEffect() override;
    
    void Render(Renderer::IRenderTarget* source, Renderer::IRenderTarget* destination, 
               Renderer::ICommandBuffer* commandBuffer) override;
    
    // Bloom parameters
    float GetIntensity() const { return intensity_; }
    void SetIntensity(float intensity) { intensity_ = intensity; }
    
    float GetThreshold() const { return threshold_; }
    void SetThreshold(float threshold) { threshold_ = threshold; }
    
    float GetSoftKnee() const { return softKnee_; }
    void SetSoftKnee(float softKnee) { softKnee_ = softKnee; }

private:
    float intensity_ = 1.0f;
    float threshold_ = 1.0f;
    float softKnee_ = 0.5f;
    
    // Bloom render targets
    std::unique_ptr<Renderer::IRenderTarget> downscaleTargets_[4];
    std::unique_ptr<Renderer::IRenderTarget> upscaleTargets_[4];
    
    // Create bloom render targets
    void CreateBloomTargets(Renderer::IRenderAPI* renderAPI, uint32_t width, uint32_t height);
};

/**
 * @brief Tone Mapping effect
 */
class ToneMappingEffect : public PostProcessEffect {
public:
    enum class Mode {
        None,
        ACES,
        Reinhard,
        Neutral
    };
    
    ToneMappingEffect();
    ~ToneMappingEffect() override;
    
    void Render(Renderer::IRenderTarget* source, Renderer::IRenderTarget* destination, 
               Renderer::ICommandBuffer* commandBuffer) override;
    
    Mode GetMode() const { return mode_; }
    void SetMode(Mode mode) { mode_ = mode; }

private:
    Mode mode_ = Mode::ACES;
};

/**
 * @brief Color Grading effect
 */
class ColorGradingEffect : public PostProcessEffect {
public:
    ColorGradingEffect();
    ~ColorGradingEffect() override;
    
    void Render(Renderer::IRenderTarget* source, Renderer::IRenderTarget* destination, 
               Renderer::ICommandBuffer* commandBuffer) override;
    
    // Color grading parameters
    float GetBrightness() const { return brightness_; }
    void SetBrightness(float brightness) { brightness_ = brightness; }
    
    float GetContrast() const { return contrast_; }
    void SetContrast(float contrast) { contrast_ = contrast; }
    
    float GetSaturation() const { return saturation_; }
    void SetSaturation(float saturation) { saturation_ = saturation; }

private:
    float brightness_ = 0.0f;
    float contrast_ = 0.0f;
    float saturation_ = 0.0f;
};

/**
 * @brief SSAO (Screen Space Ambient Occlusion) effect
 */
class SSAOEffect : public PostProcessEffect {
public:
    SSAOEffect();
    ~SSAOEffect() override;
    
    void Render(Renderer::IRenderTarget* source, Renderer::IRenderTarget* destination, 
               Renderer::ICommandBuffer* commandBuffer) override;
    
    // SSAO parameters
    float GetIntensity() const { return intensity_; }
    void SetIntensity(float intensity) { intensity_ = intensity; }
    
    float GetRadius() const { return radius_; }
    void SetRadius(float radius) { radius_ = radius; }
    
    int GetSampleCount() const { return sampleCount_; }
    void SetSampleCount(int count) { sampleCount_ = count; }

private:
    float intensity_ = 1.0f;
    float radius_ = 0.5f;
    int sampleCount_ = 16;
    
    // SSAO render target
    std::unique_ptr<Renderer::IRenderTarget> ssaoTarget_;
    
    // Create SSAO render target
    void CreateSSAOTarget(Renderer::IRenderAPI* renderAPI, uint32_t width, uint32_t height);
};

} // namespace PostProcessing
} // namespace Rendering
} // namespace Systems
} // namespace Engine
