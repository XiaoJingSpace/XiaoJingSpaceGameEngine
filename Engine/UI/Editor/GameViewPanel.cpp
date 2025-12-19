#include "GameViewPanel.h"
#include "../../Application/Application.h"
#include "../../Renderer/RenderAPI.h"
#include "../../Systems/Rendering/RenderSystem.h"
#include "../../Core/Log.h"
#include <imgui.h>
#include <chrono>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

namespace Engine {
namespace UI {

const GameViewPanel::Resolution GameViewPanel::resolutions_[] = {
    {1920, 1080, "1920x1080"},
    {1280, 720, "1280x720"},
    {1024, 768, "1024x768"},
    {800, 600, "800x600"},
    {640, 480, "640x480"},
    {3840, 2160, "4K (3840x2160)"},
    {2560, 1440, "1440p (2560x1440)"},
    {1366, 768, "1366x768"},
    {1600, 900, "1600x900"},
    {0, 0, "Free Aspect"},
    {-1, -1, "Custom"}
};

GameViewPanel::GameViewPanel() 
    : fps_(0.0f)
    , drawCalls_(0)
    , triangles_(0)
    , frameTime_(0.0f)
    , memoryUsed_(0)
    , memoryTotal_(0)
    , fpsAccumulator_(0.0f)
    , fpsFrames_(0)
    , fpsTimer_(0.0f)
{
}

void GameViewPanel::Render() {
    ImGui::Begin(title_.c_str());
    
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Viewport
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    if (canvasSize.x < 50.0f) canvasSize.x = 50.0f;
    if (canvasSize.y < 50.0f) canvasSize.y = 50.0f;
    
    // Calculate viewport size based on resolution and scale
    int targetWidth = GetResolutionWidth();
    int targetHeight = GetResolutionHeight();
    
    if (targetWidth == 0 || targetHeight == 0) {
        // Free aspect - use available space
        viewportWidth_ = static_cast<int>(canvasSize.x);
        viewportHeight_ = static_cast<int>(canvasSize.y);
    } else {
        // Calculate aspect ratio
        float aspect = static_cast<float>(targetWidth) / static_cast<float>(targetHeight);
        
        // Fit to available space while maintaining aspect ratio
        float availableAspect = canvasSize.x / canvasSize.y;
        
        if (lockAspectRatio_) {
            if (aspect > availableAspect) {
                viewportWidth_ = static_cast<int>(canvasSize.x * scale_);
                viewportHeight_ = static_cast<int>(canvasSize.x / aspect * scale_);
            } else {
                viewportWidth_ = static_cast<int>(canvasSize.y * aspect * scale_);
                viewportHeight_ = static_cast<int>(canvasSize.y * scale_);
            }
        } else {
            viewportWidth_ = static_cast<int>(targetWidth * scale_);
            viewportHeight_ = static_cast<int>(targetHeight * scale_);
        }
    }
    
    // Update render texture if needed
    if (isPlaying_) {
        UpdateRenderTexture();
        RenderGameToTexture();
    }
    
    // Draw viewport background
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImU32 bgColor = IM_COL32(20, 20, 20, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Center viewport
    float offsetX = (canvasSize.x - viewportWidth_) * 0.5f;
    float offsetY = (canvasSize.y - viewportHeight_) * 0.5f;
    
    // Render game texture if available
    if (isPlaying_ && renderTarget_) {
        // Get color texture from render target
        auto* colorTexture = renderTarget_->GetColorTexture(0);
        if (colorTexture) {
            // Get texture native handle for ImGui
            void* textureID = colorTexture->GetNativeHandle();
            if (textureID) {
                ImVec2 uv0(0, 0);
                ImVec2 uv1(1, 1);
                ImVec2 imagePos(canvasPos.x + offsetX, canvasPos.y + offsetY);
                ImVec2 imageSize(static_cast<float>(viewportWidth_), static_cast<float>(viewportHeight_));
                drawList->AddImage(textureID, imagePos, ImVec2(imagePos.x + imageSize.x, imagePos.y + imageSize.y), uv0, uv1);
            }
        }
    } else {
        // Placeholder text
        ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x + offsetX + 10, 
                                    canvasPos.y - ImGui::GetWindowPos().y + offsetY + 10));
        
        if (isPlaying_) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Playing...");
        } else {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.5f), "Game View");
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.5f), "Press Play to start");
        }
    }
    
    // Update and render stats overlay
    if (isPlaying_) {
        UpdateStats();
        RenderStats();
    }
    
    ImGui::End();
}

void GameViewPanel::RenderToolbar() {
    // Resolution dropdown
    const char* currentRes = resolutions_[selectedResolution_].name;
    if (ImGui::BeginCombo("##Resolution", currentRes)) {
        for (int i = 0; i < sizeof(resolutions_) / sizeof(resolutions_[0]); ++i) {
            bool isSelected = (selectedResolution_ == i);
            if (ImGui::Selectable(resolutions_[i].name, isSelected)) {
                selectedResolution_ = i;
                if (resolutions_[i].width == -1) {
                    useCustomResolution_ = true;
                } else {
                    useCustomResolution_ = false;
                }
                renderTextureDirty_ = true;
            }
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    
    ImGui::SameLine();
    
    // Custom resolution input (if Custom is selected)
    if (useCustomResolution_) {
        ImGui::PushItemWidth(80);
        ImGui::InputInt("W##CustomWidth", &customWidth_, 0);
        ImGui::PopItemWidth();
        ImGui::SameLine();
        ImGui::Text("x");
        ImGui::SameLine();
        ImGui::PushItemWidth(80);
        ImGui::InputInt("H##CustomHeight", &customHeight_, 0);
        ImGui::PopItemWidth();
        ImGui::SameLine();
        
        customWidth_ = std::max(1, std::min(8192, customWidth_));
        customHeight_ = std::max(1, std::min(8192, customHeight_));
        renderTextureDirty_ = true;
    }
    
    // Scale slider
    ImGui::SameLine();
    ImGui::Text("Scale:");
    ImGui::SameLine();
    ImGui::PushItemWidth(100);
    if (ImGui::SliderFloat("##Scale", &scale_, 0.1f, 2.0f, "%.2f")) {
        // Scale changed
    }
    ImGui::PopItemWidth();
    
    ImGui::SameLine();
    
    // Aspect ratio lock
    ImGui::Checkbox("Lock Aspect", &lockAspectRatio_);
    
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // Maximize on play
    ImGui::Checkbox("Maximize on Play", &maximizeOnPlay_);
}

void GameViewPanel::UpdateStats() {
    // Get frame time from ImGui (already available in ImGui context)
    float deltaTime = ImGui::GetIO().DeltaTime;
    frameTime_ = deltaTime * 1000.0f; // Convert to milliseconds
    
    // Accumulate FPS calculation
    fpsAccumulator_ += deltaTime;
    fpsFrames_++;
    fpsTimer_ += deltaTime;
    
    // Update FPS every FPS_UPDATE_INTERVAL seconds
    if (fpsTimer_ >= FPS_UPDATE_INTERVAL) {
        if (fpsFrames_ > 0 && fpsTimer_ > 0.0f) {
            fps_ = static_cast<float>(fpsFrames_) / fpsTimer_;
        } else {
            fps_ = 0.0f;
        }
        fpsAccumulator_ = 0.0f;
        fpsFrames_ = 0;
        fpsTimer_ = 0.0f;
    }
    
    // Get render statistics from RenderAPI
    auto* renderAPI = Application::Get().GetRenderAPI();
    if (renderAPI) {
        auto frameStats = renderAPI->GetFrameStats();
        drawCalls_ = frameStats.drawCalls;
        triangles_ = frameStats.triangles;
    } else {
        drawCalls_ = 0;
        triangles_ = 0;
    }
    
    // Get memory statistics (platform-specific)
    // Note: This is a simplified implementation
    // Full implementation would query platform memory APIs
    #ifdef _WIN32
        MEMORYSTATUSEX memInfo;
        memInfo.dwLength = sizeof(MEMORYSTATUSEX);
        GlobalMemoryStatusEx(&memInfo);
        memoryTotal_ = memInfo.ullTotalPhys;
        memoryUsed_ = memInfo.ullTotalPhys - memInfo.ullAvailPhys;
    #else
        // Linux/macOS memory query would go here
        memoryTotal_ = 0;
        memoryUsed_ = 0;
    #endif
}

void GameViewPanel::RenderStats() {
    // Position stats overlay at top-left of viewport
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    // Calculate viewport offset
    int targetWidth = resolutions_[selectedResolution_].width;
    int targetHeight = resolutions_[selectedResolution_].height;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    
    if (targetWidth > 0 && targetHeight > 0) {
        float aspect = static_cast<float>(targetWidth) / static_cast<float>(targetHeight);
        float availableAspect = canvasSize.x / canvasSize.y;
        
        if (aspect > availableAspect) {
            offsetX = (canvasSize.x - canvasSize.x * scale_) * 0.5f;
            offsetY = (canvasSize.y - canvasSize.x / aspect * scale_) * 0.5f;
        } else {
            offsetX = (canvasSize.x - canvasSize.y * aspect * scale_) * 0.5f;
            offsetY = (canvasSize.y - canvasSize.y * scale_) * 0.5f;
        }
    }
    
    ImGui::SetNextWindowPos(ImVec2(canvasPos.x + offsetX + 10, canvasPos.y + offsetY + 30), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.7f);
    
    if (ImGui::Begin("GameViewStats", nullptr, 
                     ImGuiWindowFlags_NoTitleBar | 
                     ImGuiWindowFlags_NoResize | 
                     ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoInputs)) {
        // FPS display with color coding
        ImVec4 fpsColor = ImVec4(0.0f, 1.0f, 0.0f, 1.0f); // Green
        if (fps_ < 30.0f) {
            fpsColor = ImVec4(1.0f, 0.0f, 0.0f, 1.0f); // Red
        } else if (fps_ < 60.0f) {
            fpsColor = ImVec4(1.0f, 1.0f, 0.0f, 1.0f); // Yellow
        }
        ImGui::TextColored(fpsColor, "FPS: %.1f", fps_);
        
        // Frame time
        ImGui::Text("Frame Time: %.2f ms", frameTime_);
        
        // Draw calls
        ImGui::Text("Draw Calls: %u", drawCalls_);
        
        // Triangles
        ImGui::Text("Triangles: %u", triangles_);
        
        ImGui::End();
    }
}

void GameViewPanel::GetViewportSize(int* width, int* height) const {
    if (width) *width = viewportWidth_;
    if (height) *height = viewportHeight_;
}

void GameViewPanel::UpdateRenderTexture() {
    if (!isPlaying_) return;
    
    int targetWidth = GetResolutionWidth();
    int targetHeight = GetResolutionHeight();
    
    if (targetWidth <= 0 || targetHeight <= 0) {
        targetWidth = viewportWidth_;
        targetHeight = viewportHeight_;
    }
    
    if (targetWidth <= 0 || targetHeight <= 0) {
        return; // Invalid size
    }
    
    auto* renderAPI = Application::Get().GetRenderAPI();
    if (!renderAPI) {
        return;
    }
    
    // Check if we need to recreate render texture
    bool needsRecreate = renderTextureDirty_ || !renderTarget_ || 
                         renderTarget_->GetWidth() != static_cast<uint32_t>(targetWidth) ||
                         renderTarget_->GetHeight() != static_cast<uint32_t>(targetHeight);
    
    if (needsRecreate) {
        // Create render target (RenderTargetDesc will create textures internally)
        Renderer::RenderTargetDesc rtDesc;
        rtDesc.width = static_cast<uint32_t>(targetWidth);
        rtDesc.height = static_cast<uint32_t>(targetHeight);
        rtDesc.colorFormat = Renderer::TextureFormat::RGBA8_UNORM;
        rtDesc.depthFormat = Renderer::TextureFormat::D24_UNORM_S8_UINT;
        rtDesc.colorBufferCount = 1;
        rtDesc.hasDepthStencil = true;
        
        renderTarget_ = renderAPI->CreateRenderTarget(rtDesc);
        renderTextureDirty_ = false;
    }
}

void GameViewPanel::RenderGameToTexture() {
    if (!isPlaying_ || !renderTarget_) return;
    
    auto* renderAPI = Application::Get().GetRenderAPI();
    if (!renderAPI) {
        return;
    }
    
    // Get RenderSystem from Application (would need to be exposed)
    // For now, we'll use a simplified approach - get scene and render directly
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return;
    }
    
    // Create command buffer
    auto commandBuffer = renderAPI->CreateCommandBuffer(true);
    if (!commandBuffer) {
        return;
    }
    
    commandBuffer->Begin();
    
    // Set render target
    commandBuffer->SetRenderTarget(renderTarget_.get());
    
    // Clear render target
    Renderer::ClearValue clearValue;
    clearValue.color[0] = 0.2f;
    clearValue.color[1] = 0.2f;
    clearValue.color[2] = 0.2f;
    clearValue.color[3] = 1.0f;
    clearValue.depth = 1.0f;
    clearValue.stencil = 0;
    
    commandBuffer->ClearRenderTarget(renderTarget_.get(), 
                                     Renderer::ClearFlags::Color | Renderer::ClearFlags::Depth, 
                                     clearValue);
    
    // Set viewport
    Renderer::Viewport viewport;
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(renderTarget_->GetWidth());
    viewport.height = static_cast<float>(renderTarget_->GetHeight());
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    commandBuffer->SetViewport(viewport);
    
    // Set scissor
    Renderer::ScissorRect scissor;
    scissor.x = 0;
    scissor.y = 0;
    scissor.width = renderTarget_->GetWidth();
    scissor.height = renderTarget_->GetHeight();
    commandBuffer->SetScissorRect(scissor);
    
    // Get RenderSystem and render scene to texture
    auto* renderSystem = Application::Get().GetRenderSystem();
    if (renderSystem) {
        // Render scene to the render target
        renderSystem->Render(renderTarget_.get());
    } else {
        // Fallback: just clear the render target
        commandBuffer->End();
        renderAPI->SubmitCommandBuffer(commandBuffer.get());
    }
}
