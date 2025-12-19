#pragma once

#include "../../../Core/Component/Component.h"
#include "../../../Renderer/RenderAPI.h"
#include <vector>
#include <memory>

namespace Engine {
namespace Systems {
namespace Rendering {
namespace PostProcessing {

// Forward declarations
class PostProcessEffect;

/**
 * @brief Post Processing Stack
 * 
 * Manages a collection of post-processing effects
 */
class PostProcessingStack : public Core::Component {
public:
    PostProcessingStack();
    ~PostProcessingStack() override;
    
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    
    /**
     * @brief Add post-processing effect
     */
    void AddEffect(std::shared_ptr<PostProcessEffect> effect);
    
    /**
     * @brief Remove post-processing effect
     */
    void RemoveEffect(std::shared_ptr<PostProcessEffect> effect);
    
    /**
     * @brief Get all effects
     */
    const std::vector<std::shared_ptr<PostProcessEffect>>& GetEffects() const { return effects_; }
    
    /**
     * @brief Render post-processing stack
     */
    void Render(Renderer::IRenderTarget* source, Renderer::IRenderTarget* destination, Renderer::ICommandBuffer* commandBuffer);
    
    /**
     * @brief Set enabled
     */
    void SetEnabled(bool enabled) { enabled_ = enabled; }
    
    /**
     * @brief Get enabled
     */
    bool GetEnabled() const { return enabled_; }

private:
    std::vector<std::shared_ptr<PostProcessEffect>> effects_;
    bool enabled_ = true;
    
    // Temporary render targets for ping-pong rendering
    std::vector<std::unique_ptr<Renderer::IRenderTarget>> tempRenderTargets_;
    
    // Create temporary render targets if needed
    void EnsureTempRenderTargets(Renderer::IRenderAPI* renderAPI, uint32_t width, uint32_t height);
};

} // namespace PostProcessing
} // namespace Rendering
} // namespace Systems
} // namespace Engine
