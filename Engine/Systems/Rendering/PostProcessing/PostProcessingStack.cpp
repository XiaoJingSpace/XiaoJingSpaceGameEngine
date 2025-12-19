#include "PostProcessingStack.h"
#include "PostProcessEffect.h"
#include "../../../Application/Application.h"
#include "../../../Renderer/RenderAPI.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace Rendering {
namespace PostProcessing {

PostProcessingStack::PostProcessingStack() {
}

PostProcessingStack::~PostProcessingStack() {
}

ECS::ComponentTypeId PostProcessingStack::GetTypeId() const {
    return ECS::GetComponentTypeId<PostProcessingStack>();
}

void PostProcessingStack::OnCreate() {
    Core::Component::OnCreate();
}

void PostProcessingStack::OnDestroy() {
    tempRenderTargets_.clear();
    effects_.clear();
    Core::Component::OnDestroy();
}

void PostProcessingStack::AddEffect(std::shared_ptr<PostProcessEffect> effect) {
    if (!effect) {
        return;
    }
    
    effects_.push_back(effect);
}

void PostProcessingStack::RemoveEffect(std::shared_ptr<PostProcessEffect> effect) {
    if (!effect) {
        return;
    }
    
    auto it = std::find(effects_.begin(), effects_.end(), effect);
    if (it != effects_.end()) {
        effects_.erase(it);
    }
}

void PostProcessingStack::Render(Renderer::IRenderTarget* source, Renderer::IRenderTarget* destination, 
                                 Renderer::ICommandBuffer* commandBuffer) {
    if (!enabled_ || effects_.empty() || !source || !destination || !commandBuffer) {
        return;
    }
    
    auto* renderAPI = Application::Get().GetRenderAPI();
    if (!renderAPI) {
        return;
    }
    
    uint32_t width = source->GetWidth();
    uint32_t height = source->GetHeight();
    
    // Ensure temporary render targets exist
    EnsureTempRenderTargets(renderAPI, width, height);
    
    // Ping-pong rendering: alternate between source and temp targets
    Renderer::IRenderTarget* currentSource = source;
    Renderer::IRenderTarget* currentDest = nullptr;
    
    for (size_t i = 0; i < effects_.size(); ++i) {
        auto& effect = effects_[i];
        if (!effect || !effect->GetEnabled()) {
            continue;
        }
        
        // Determine destination
        if (i == effects_.size() - 1) {
            // Last effect renders to final destination
            currentDest = destination;
        } else {
            // Intermediate effects use temp render targets
            currentDest = tempRenderTargets_[i % tempRenderTargets_.size()].get();
        }
        
        // Render effect
        effect->Render(currentSource, currentDest, commandBuffer);
        
        // Swap source and dest for next effect
        currentSource = currentDest;
    }
}

void PostProcessingStack::EnsureTempRenderTargets(Renderer::IRenderAPI* renderAPI, uint32_t width, uint32_t height) {
    if (!renderAPI) {
        return;
    }
    
    // Create enough temp render targets for ping-pong rendering
    size_t neededCount = effects_.size() > 1 ? effects_.size() - 1 : 0;
    
    while (tempRenderTargets_.size() < neededCount) {
        Renderer::RenderTargetDesc rtDesc;
        rtDesc.width = width;
        rtDesc.height = height;
        rtDesc.colorFormat = Renderer::TextureFormat::RGBA16_FLOAT;  // HDR format
        rtDesc.depthFormat = Renderer::TextureFormat::D24_UNORM_S8_UINT;
        rtDesc.colorBufferCount = 1;
        rtDesc.hasDepthStencil = false;  // Post-processing doesn't need depth
        
        auto tempTarget = renderAPI->CreateRenderTarget(rtDesc);
        if (tempTarget) {
            tempRenderTargets_.push_back(std::move(tempTarget));
        } else {
            break;  // Failed to create, stop trying
        }
    }
}

} // namespace PostProcessing
} // namespace Rendering
} // namespace Systems
} // namespace Engine
