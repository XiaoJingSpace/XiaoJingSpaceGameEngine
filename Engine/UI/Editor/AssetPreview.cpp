#include "AssetPreview.h"
#include "../../Asset/TextureAsset.h"
#include "../../Asset/TextureManager.h"
#include "../../Asset/MeshAsset.h"
#include "../../Asset/AudioClip.h"
#include "../../Asset/Material.h"
#include "../../Asset/ShaderAsset.h"
#include "../../Asset/AnimationClip.h"
#include "../../Asset/AssetManager.h"
#include "../../Asset/PrefabManager.h"
#include "../../Renderer/RenderAPI.h"
#include "../../Renderer/Material.h"
#include "../../Application/Application.h"
#include "../../Systems/Input/Input.h"
#include "../../Core/Log.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <memory>
#include <fstream>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

AssetPreview::AssetPreview()
    : meshPreviewRotationX_(30.0f)
    , meshPreviewRotationY_(45.0f)
    , meshPreviewZoom_(1.0f)
    , meshPreviewAutoRotate_(false)
{
}

AssetPreview::~AssetPreview() = default;

void AssetPreview::RenderTexturePreview(Asset::TextureAsset* texture, const ImVec2& size, bool showInfo) {
    if (!texture) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "No texture loaded");
        return;
    }
    
    // Ensure texture is applied (creates render texture if needed)
    if (!texture->GetRenderTexture()) {
        texture->Apply();
    }
    
    // Get texture handle for ImGui
    auto* renderTexture = texture->GetRenderTexture();
    if (!renderTexture) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Texture not initialized");
        return;
    }
    
    // Get texture ID (this is backend-specific, using void* for now)
    void* textureHandle = renderTexture->GetNativeHandle();
    if (!textureHandle) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Texture handle not available");
        return;
    }
    
    // Cast to ImTextureID (ImGui's texture ID type)
    ImTextureID textureId = reinterpret_cast<ImTextureID>(textureHandle);
    
    // Calculate aspect ratio
    int width = texture->width();
    int height = texture->height();
    float aspect = static_cast<float>(width) / static_cast<float>(height);
    
    // Calculate display size maintaining aspect ratio
    ImVec2 displaySize = size;
    if (aspect > 1.0f) {
        displaySize.y = size.x / aspect;
    } else {
        displaySize.x = size.y * aspect;
    }
    
    // Center the preview
    ImVec2 cursorPos = ImGui::GetCursorPos();
    ImVec2 windowSize = ImGui::GetContentRegionAvail();
    float offsetX = (windowSize.x - displaySize.x) * 0.5f;
    float offsetY = (windowSize.y - displaySize.y) * 0.5f;
    
    ImGui::SetCursorPos(ImVec2(cursorPos.x + offsetX, cursorPos.y + offsetY));
    
    // Render texture
    ImGui::Image(textureId, displaySize, ImVec2(0, 0), ImVec2(1, 1));
    
    // Render info overlay
    if (showInfo) {
        RenderTextureInfo(texture);
    }
}

void AssetPreview::RenderMeshPreview(Asset::MeshAsset* mesh, const ImVec2& size, bool showInfo) {
    if (!mesh) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "No mesh loaded");
        return;
    }
    
    // Create a simple preview area
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw border
    ImU32 borderColor = IM_COL32(100, 100, 100, 255);
    drawList->AddRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), borderColor);
    
    // Simple wireframe visualization
    ImVec2 center = ImVec2(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
    
    size_t vertexCount = mesh->GetVertexCount();
    size_t indexCount = mesh->GetIndexCount();
    
    if (vertexCount > 0 && indexCount > 0) {
        // Calculate bounding box
        const auto& vertices = mesh->GetVertices();
        if (!vertices.empty()) {
            Math::Vector3d minBounds = vertices[0];
            Math::Vector3d maxBounds = vertices[0];
            
            for (const auto& v : vertices) {
                minBounds.x = std::min(minBounds.x, v.x);
                minBounds.y = std::min(minBounds.y, v.y);
                minBounds.z = std::min(minBounds.z, v.z);
                maxBounds.x = std::max(maxBounds.x, v.x);
                maxBounds.y = std::max(maxBounds.y, v.y);
                maxBounds.z = std::max(maxBounds.z, v.z);
            }
            
            // Calculate scale to fit preview
            Math::Vector3d size = maxBounds - minBounds;
            double maxSize = std::max({size.x, size.y, size.z});
            if (maxSize < 0.001) maxSize = 1.0;
            
            float previewScale = std::min(canvasSize.x, canvasSize.y) * 0.4f / static_cast<float>(maxSize);
            previewScale *= meshPreviewZoom_;
            
            // Simple orthographic projection (XY plane, Z depth)
            // Apply rotation
            float cosY = std::cos(meshPreviewRotationY_ * 3.14159f / 180.0f);
            float sinY = std::sin(meshPreviewRotationY_ * 3.14159f / 180.0f);
            float cosX = std::cos(meshPreviewRotationX_ * 3.14159f / 180.0f);
            float sinX = std::sin(meshPreviewRotationX_ * 3.14159f / 180.0f);
            
            // Project vertices to screen space
            std::vector<ImVec2> screenVertices;
            screenVertices.reserve(vertexCount);
            
            Math::Vector3d centerBounds = (minBounds + maxBounds) * 0.5;
            
            for (const auto& v : vertices) {
                // Apply rotation
                Math::Vector3d rotated;
                rotated.x = (v.x - centerBounds.x) * cosY - (v.z - centerBounds.z) * sinY;
                rotated.z = (v.x - centerBounds.x) * sinY + (v.z - centerBounds.z) * cosY;
                rotated.y = (v.y - centerBounds.y) * cosX - rotated.z * sinX;
                
                // Project to screen (simple orthographic)
                float screenX = center.x + static_cast<float>(rotated.x * previewScale);
                float screenY = center.y - static_cast<float>(rotated.y * previewScale); // Invert Y
                
                screenVertices.push_back(ImVec2(screenX, screenY));
            }
            
            // Draw wireframe using indices
            const auto& indices = mesh->GetIndices();
            ImU32 wireColor = IM_COL32(100, 200, 255, 255);
            
            // Draw edges (every 3 indices form a triangle)
            for (size_t i = 0; i < indexCount; i += 3) {
                if (i + 2 < indexCount) {
                    uint32_t idx0 = indices[i];
                    uint32_t idx1 = indices[i + 1];
                    uint32_t idx2 = indices[i + 2];
                    
                    if (idx0 < screenVertices.size() && idx1 < screenVertices.size() && idx2 < screenVertices.size()) {
                        // Draw triangle edges
                        drawList->AddLine(screenVertices[idx0], screenVertices[idx1], wireColor);
                        drawList->AddLine(screenVertices[idx1], screenVertices[idx2], wireColor);
                        drawList->AddLine(screenVertices[idx2], screenVertices[idx0], wireColor);
                    }
                }
            }
        }
    } else {
        // Fallback: Draw bounding box representation
        float scale = std::min(canvasSize.x, canvasSize.y) * 0.3f;
        ImVec2 boxMin = ImVec2(center.x - scale, center.y - scale);
        ImVec2 boxMax = ImVec2(center.x + scale, center.y + scale);
        
        ImU32 wireColor = IM_COL32(100, 200, 255, 255);
        drawList->AddRect(boxMin, boxMax, wireColor);
        drawList->AddLine(boxMin, boxMax, wireColor);
        drawList->AddLine(ImVec2(boxMax.x, boxMin.y), ImVec2(boxMin.x, boxMax.y), wireColor);
    }
    
    // Update auto-rotation
    if (meshPreviewAutoRotate_) {
        meshPreviewRotationY_ += ImGui::GetIO().DeltaTime * 30.0f;
        if (meshPreviewRotationY_ > 360.0f) {
            meshPreviewRotationY_ -= 360.0f;
        }
    }
    
    // Controls
    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX(), ImGui::GetCursorPosY() + canvasSize.y + 5));
    
    if (ImGui::Button("Auto Rotate")) {
        meshPreviewAutoRotate_ = !meshPreviewAutoRotate_;
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset View")) {
        meshPreviewRotationX_ = 30.0f;
        meshPreviewRotationY_ = 45.0f;
        meshPreviewZoom_ = 1.0f;
    }
    
    ImGui::SliderFloat("Zoom", &meshPreviewZoom_, 0.1f, 3.0f);
    
    // Render info overlay
    if (showInfo) {
        RenderMeshInfo(mesh);
    }
}

void AssetPreview::RenderAudioPreview(Asset::AudioClip* audioClip, const ImVec2& size, bool showInfo) {
    if (!audioClip) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "No audio clip loaded");
        return;
    }
    
    // Render waveform
    RenderWaveform(audioClip, size);
    
    // Render info overlay
    if (showInfo) {
        RenderAudioInfo(audioClip);
    }
}

void AssetPreview::RenderAssetPreview(const std::string& filePath, const ImVec2& size) {
    if (filePath.empty()) {
        return;
    }
    
    fs::path path(filePath);
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    // Load asset based on extension
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".bmp") {
        // Texture preview
        auto& textureManager = Asset::TextureManager::GetInstance();
        auto texture = textureManager.LoadTexture(filePath);
        if (texture) {
            RenderTexturePreview(texture.get(), size, true);
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load texture");
        }
    } else if (ext == ".obj" || ext == ".fbx" || ext == ".dae" || ext == ".gltf" || ext == ".glb") {
        // Mesh preview
        auto mesh = std::make_unique<Asset::MeshAsset>();
        if (mesh->LoadFromFile(filePath)) {
            RenderMeshPreview(mesh.get(), size, true);
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load mesh");
        }
    } else if (ext == ".wav" || ext == ".mp3" || ext == ".ogg") {
        // Audio preview
        auto audioClip = std::make_unique<Asset::AudioClip>();
        if (audioClip->LoadFromFile(filePath)) {
            RenderAudioPreview(audioClip.get(), size, true);
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load audio clip");
        }
    } else {
        // Generic preview
        ImGui::Text("Preview not available for this asset type");
        ImGui::Text("File: %s", path.filename().string().c_str());
    }
}

ImVec2 AssetPreview::GetPreviewSize(const std::string& filePath) {
    fs::path path(filePath);
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".bmp") {
        return ImVec2(256, 256); // Texture preview
    } else if (ext == ".obj" || ext == ".fbx" || ext == ".dae" || ext == ".gltf" || ext == ".glb") {
        return ImVec2(256, 256); // Mesh preview
    } else if (ext == ".wav" || ext == ".mp3" || ext == ".ogg") {
        return ImVec2(400, 150); // Audio preview (wider for waveform)
    } else {
        return ImVec2(200, 100); // Generic preview
    }
}

bool AssetPreview::SupportsPreview(const std::string& filePath) {
    fs::path path(filePath);
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".bmp" ||
           ext == ".obj" || ext == ".fbx" || ext == ".dae" || ext == ".gltf" || ext == ".glb" ||
           ext == ".wav" || ext == ".mp3" || ext == ".ogg";
}

void AssetPreview::RenderTextureInfo(Asset::TextureAsset* texture) {
    if (!texture) return;
    
    ImGui::BeginTooltip();
    ImGui::Text("Width: %d", texture->width());
    ImGui::Text("Height: %d", texture->height());
    ImGui::Text("Format: %d", static_cast<int>(texture->format()));
    ImGui::EndTooltip();
}

void AssetPreview::RenderMeshInfo(Asset::MeshAsset* mesh) {
    if (!mesh) return;
    
    ImGui::BeginTooltip();
    ImGui::Text("Vertices: %zu", mesh->GetVertexCount());
    ImGui::Text("Triangles: %zu", mesh->GetIndexCount() / 3);
    ImGui::Text("Submeshes: %zu", mesh->GetSubmeshCount());
    ImGui::EndTooltip();
}

void AssetPreview::RenderAudioInfo(Asset::AudioClip* audioClip) {
    if (!audioClip) return;
    
    ImGui::BeginTooltip();
    ImGui::Text("Duration: %.2f s", audioClip->GetLength());
    ImGui::Text("Channels: %d", audioClip->GetChannels());
    ImGui::Text("Sample Rate: %d Hz", audioClip->GetFrequency());
    ImGui::EndTooltip();
}

void AssetPreview::RenderWaveform(Asset::AudioClip* audioClip, const ImVec2& size) {
    if (!audioClip) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(20, 20, 20, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw border
    ImU32 borderColor = IM_COL32(100, 100, 100, 255);
    drawList->AddRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), borderColor);
    
    // Generate and draw waveform from audio data
    const auto& audioData = audioClip->GetData();
    ImVec2 center = ImVec2(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
    ImU32 waveColor = IM_COL32(100, 200, 255, 255);
    
    if (!audioData.empty() && audioClip->GetBitsPerSample() > 0) {
        // Extract sample values from audio data
        int channels = audioClip->GetChannels();
        int bitsPerSample = audioClip->GetBitsPerSample();
        int bytesPerSample = bitsPerSample / 8;
        int samplesPerChannel = static_cast<int>(audioData.size()) / (channels * bytesPerSample);
        
        if (samplesPerChannel > 0) {
            // Downsample for display (take every Nth sample)
            int displaySamples = static_cast<int>(canvasSize.x);
            int step = std::max(1, samplesPerChannel / displaySamples);
            
            float amplitude = canvasSize.y * 0.4f;
            std::vector<ImVec2> waveformPoints;
            waveformPoints.reserve(displaySamples);
            
            for (int i = 0; i < displaySamples && i * step < samplesPerChannel; ++i) {
                int sampleIndex = i * step;
                int byteOffset = sampleIndex * channels * bytesPerSample;
                
                if (byteOffset + bytesPerSample <= static_cast<int>(audioData.size())) {
                    // Read sample value (assuming 16-bit signed)
                    int16_t sampleValue = 0;
                    if (bytesPerSample == 2) {
                        sampleValue = static_cast<int16_t>(
                            (static_cast<uint16_t>(audioData[byteOffset + 1]) << 8) |
                            static_cast<uint16_t>(audioData[byteOffset])
                        );
                    } else if (bytesPerSample == 1) {
                        sampleValue = static_cast<int16_t>(audioData[byteOffset]) - 128;
                        sampleValue *= 256;
                    }
                    
                    // Normalize to [-1, 1]
                    float normalized = static_cast<float>(sampleValue) / 32768.0f;
                    
                    float x = canvasPos.x + static_cast<float>(i) / displaySamples * canvasSize.x;
                    float y = center.y - normalized * amplitude;
                    
                    waveformPoints.push_back(ImVec2(x, y));
                }
            }
            
            // Draw waveform lines
            for (size_t i = 1; i < waveformPoints.size(); ++i) {
                drawList->AddLine(waveformPoints[i - 1], waveformPoints[i], waveColor);
            }
            
            // Draw center line
            drawList->AddLine(
                ImVec2(canvasPos.x, center.y),
                ImVec2(canvasPos.x + canvasSize.x, center.y),
                IM_COL32(100, 100, 100, 128)
            );
        } else {
            // Fallback: Draw placeholder sine wave
            float amplitude = canvasSize.y * 0.3f;
            float frequency = 5.0f;
            float phase = ImGui::GetTime() * 2.0f;
            
            for (int i = 0; i < static_cast<int>(canvasSize.x); i += 2) {
                float x = canvasPos.x + i;
                float t = static_cast<float>(i) / canvasSize.x * frequency * 2.0f * 3.14159f + phase;
                float y = center.y + std::sin(t) * amplitude;
                
                if (i > 0) {
                    float prevX = canvasPos.x + (i - 2);
                    float prevT = static_cast<float>(i - 2) / canvasSize.x * frequency * 2.0f * 3.14159f + phase;
                    float prevY = center.y + std::sin(prevT) * amplitude;
                    drawList->AddLine(ImVec2(prevX, prevY), ImVec2(x, y), waveColor);
                }
            }
        }
    } else {
        // No audio data - draw placeholder
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "No audio data available");
    }
    
    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX(), ImGui::GetCursorPosY() + canvasSize.y + 5));
}

void AssetPreview::Render3DModelPreview(Asset::MeshAsset* mesh, const ImVec2& size, bool showInfo) {
    // Enhanced 3D model preview with rotation and zoom controls
    RenderMeshPreview(mesh, size, showInfo);
    
    // Handle mouse interaction for rotation
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    if (ImGui::IsItemHovered()) {
        // Mouse drag for rotation
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
            meshPreviewRotationY_ += delta.x * 0.5f;
            meshPreviewRotationX_ += delta.y * 0.5f;
            ImGui::ResetMouseDragDelta(ImGuiMouseButton_Left);
        }
        
        // Mouse wheel for zoom
        float wheel = ImGui::GetIO().MouseWheel;
        if (wheel != 0.0f) {
            meshPreviewZoom_ += wheel * 0.1f;
            meshPreviewZoom_ = std::max(0.1f, std::min(3.0f, meshPreviewZoom_));
        }
    }
}

void AssetPreview::RenderAnimationPreview(const std::string& animationPath, const ImVec2& size) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Try to load animation
    auto animation = Asset::AssetManager::GetInstance().LoadAsset(animationPath);
    if (!animation) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load animation");
        return;
    }
    
    // Animation preview controls
    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX(), ImGui::GetCursorPosY() + canvasSize.y + 5));
    
    // Play/Pause button
    if (ImGui::Button(animationPreviewPlaying_ ? "Pause" : "Play")) {
        animationPreviewPlaying_ = !animationPreviewPlaying_;
    }
    ImGui::SameLine();
    
    // Stop button
    if (ImGui::Button("Stop")) {
        animationPreviewPlaying_ = false;
        animationPreviewTime_ = 0.0f;
    }
    ImGui::SameLine();
    
    // Time slider
    float duration = 10.0f; // Default duration
    if (ImGui::SliderFloat("Time", &animationPreviewTime_, 0.0f, duration)) {
        // Time changed
    }
    
    // Speed control
    ImGui::SliderFloat("Speed", &animationPreviewSpeed_, 0.0f, 2.0f);
    
    // Update animation time
    if (animationPreviewPlaying_) {
        animationPreviewTime_ += ImGui::GetIO().DeltaTime * animationPreviewSpeed_;
        if (animationPreviewTime_ > duration) {
            animationPreviewTime_ = 0.0f;
        }
    }
    
    // Draw animation timeline
    ImVec2 timelinePos = ImVec2(canvasPos.x, canvasPos.y + canvasSize.y - 30);
    ImVec2 timelineSize = ImVec2(canvasSize.x, 20);
    
    // Timeline background
    drawList->AddRectFilled(timelinePos, 
                            ImVec2(timelinePos.x + timelineSize.x, timelinePos.y + timelineSize.y),
                            IM_COL32(50, 50, 50, 255));
    
    // Current time indicator
    float timeRatio = animationPreviewTime_ / duration;
    float indicatorX = timelinePos.x + timeRatio * timelineSize.x;
    drawList->AddLine(ImVec2(indicatorX, timelinePos.y),
                     ImVec2(indicatorX, timelinePos.y + timelineSize.y),
                     IM_COL32(255, 255, 0, 255), 2.0f);
    
    // Draw keyframes (placeholder)
    // In a full implementation, would show actual keyframes from animation
}

void AssetPreview::RenderMaterialPreview(const std::string& materialPath, const ImVec2& size) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Try to load material
    auto material = Asset::AssetManager::GetInstance().LoadAsset<Asset::Material>(materialPath);
    if (!material) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load material");
        return;
    }
    
    // Draw material preview sphere
    ImVec2 center(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
    float radius = std::min(canvasSize.x, canvasSize.y) * 0.3f;
    
    // In full implementation, would render material using RenderTexture
    // For now, draw a placeholder sphere with material color
    auto* shader = material->shader();
    if (shader) {
        // Try to get main color property
        const auto& properties = shader->GetProperties();
        for (const auto& prop : properties) {
            if (prop.type == Asset::ShaderAsset::PropertyType::Color) {
                Asset::Color color = material->GetColor(prop.name);
                ImU32 sphereColor = IM_COL32(
                    static_cast<int>(color.r * 255),
                    static_cast<int>(color.g * 255),
                    static_cast<int>(color.b * 255),
                    static_cast<int>(color.a * 255)
                );
                drawList->AddCircleFilled(center, radius, sphereColor);
                break;
            }
        }
    }
    
    drawList->AddCircle(center, radius, IM_COL32(255, 255, 255, 255), 0, 2.0f);
    
    // Draw material info
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x + 10,
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y - 40));
    ImGui::Text("Material: %s", material->GetName().c_str());
    if (shader) {
        ImGui::Text("Shader: %s", shader->GetName().c_str());
    }
    
    // Update cursor
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x,
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y));
}

void AssetPreview::RenderShaderPreview_OLD(const std::string& shaderPath, const ImVec2& size) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Try to load material
    auto materialAsset = Asset::AssetManager::GetInstance().LoadAsset<Asset::Material>(materialPath);
    if (!materialAsset) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load material");
        return;
    }
    
    // Material preview (simplified - would use actual rendering in full implementation)
    ImVec2 center = ImVec2(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
    float radius = std::min(canvasSize.x, canvasSize.y) * 0.3f;
    
    // Draw sphere representation with material color
    auto* shader = materialAsset->shader();
    ImU32 sphereColor = IM_COL32(100, 150, 200, 255);
    if (shader) {
        // Try to get main color property
        const auto& properties = shader->GetProperties();
        for (const auto& prop : properties) {
            if (prop.type == Asset::ShaderAsset::PropertyType::Color) {
                Asset::Color color = materialAsset->GetColor(prop.name);
                sphereColor = IM_COL32(
                    static_cast<int>(color.r * 255),
                    static_cast<int>(color.g * 255),
                    static_cast<int>(color.b * 255),
                    static_cast<int>(color.a * 255)
                );
                break;
            }
        }
    }
    drawList->AddCircleFilled(center, radius, sphereColor, 32);
    drawList->AddCircle(center, radius, IM_COL32(255, 255, 255, 255), 32, 2.0f);
    
    // Draw material info
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x + 10,
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y - 40));
    ImGui::Text("Material: %s", materialAsset->GetName().c_str());
    if (shader) {
        ImGui::Text("Shader: %s", shader->GetName().c_str());
    }
    
    // Material preview controls
    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX(), ImGui::GetCursorPosY() + canvasSize.y + 5));
    
    // Rotation controls
    ImGui::SliderFloat("Rotation X", &materialPreviewRotationX_, -90.0f, 90.0f);
    ImGui::SliderFloat("Rotation Y", &materialPreviewRotationY_, 0.0f, 360.0f);
    ImGui::SliderFloat("Zoom", &materialPreviewZoom_, 0.1f, 3.0f);
    
    // Handle mouse interaction
    if (ImGui::IsItemHovered()) {
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
            materialPreviewRotationY_ += delta.x * 0.5f;
            materialPreviewRotationX_ += delta.y * 0.5f;
            ImGui::ResetMouseDragDelta(ImGuiMouseButton_Left);
        }
        
        float wheel = ImGui::GetIO().MouseWheel;
        if (wheel != 0.0f) {
            materialPreviewZoom_ += wheel * 0.1f;
            materialPreviewZoom_ = std::max(0.1f, std::min(3.0f, materialPreviewZoom_));
        }
    }
}

void AssetPreview::RenderShaderPreview(const std::string& shaderPath, const ImVec2& size) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Try to load shader
    auto shaderAsset = Asset::AssetManager::GetInstance().LoadAsset<Asset::ShaderAsset>(shaderPath);
    if (!shaderAsset) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load shader");
        return;
    }
    
    // Shader preview (simplified - would use actual rendering in full implementation)
    ImVec2 center = ImVec2(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
    float radius = std::min(canvasSize.x, canvasSize.y) * 0.3f;
    
    // Draw preview representation
    drawList->AddCircleFilled(center, radius, IM_COL32(200, 100, 150, 255), 32);
    drawList->AddCircle(center, radius, IM_COL32(255, 255, 255, 255), 32, 2.0f);
    
    // Draw shader info
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x + 10,
                               canvasPos.y - ImGui::GetWindowPos().y + canvasSize.y - 40));
    ImGui::Text("Shader: %s", shaderAsset->GetName().c_str());
    const auto& properties = shaderAsset->GetProperties();
    ImGui::Text("Properties: %zu", properties.size());
    
    // Shader preview controls
    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX(), ImGui::GetCursorPosY() + canvasSize.y + 5));
    
    // Rotation controls
    ImGui::SliderFloat("Rotation X", &materialPreviewRotationX_, -90.0f, 90.0f);
    ImGui::SliderFloat("Rotation Y", &materialPreviewRotationY_, 0.0f, 360.0f);
    ImGui::SliderFloat("Zoom", &materialPreviewZoom_, 0.1f, 3.0f);
    
    // Handle mouse interaction
    if (ImGui::IsItemHovered()) {
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
            materialPreviewRotationY_ += delta.x * 0.5f;
            materialPreviewRotationX_ += delta.y * 0.5f;
            ImGui::ResetMouseDragDelta(ImGuiMouseButton_Left);
        }
        
        float wheel = ImGui::GetIO().MouseWheel;
        if (wheel != 0.0f) {
            materialPreviewZoom_ += wheel * 0.1f;
            materialPreviewZoom_ = std::max(0.1f, std::min(3.0f, materialPreviewZoom_));
        }
    }
}

void AssetPreview::RenderFontPreview(const std::string& fontPath, const ImVec2& size) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(255, 255, 255, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Font preview text
    ImVec2 textPos = ImVec2(canvasPos.x + 10, canvasPos.y + 10);
    
    // Sample text
    const char* sampleText = "The quick brown fox jumps over the lazy dog\n"
                            "ABCDEFGHIJKLMNOPQRSTUVWXYZ\n"
                            "abcdefghijklmnopqrstuvwxyz\n"
                            "0123456789 !@#$%^&*()";
    
    // Draw text using ImGui (would use actual font in full implementation)
    ImGui::SetCursorScreenPos(textPos);
    ImGui::PushTextWrapPos(canvasPos.x + canvasSize.x - 10);
    ImGui::Text("%s", sampleText);
    ImGui::PopTextWrapPos();
    
    // Font info
    ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX(), ImGui::GetCursorPosY() + canvasSize.y + 5));
    ImGui::Text("Font: %s", fs::path(fontPath).filename().string().c_str());
    ImGui::Text("Size: 12pt");
    ImGui::Text("Style: Regular");
}

void AssetPreview::RenderAssetPreview(const std::string& filePath, const ImVec2& size) {
    if (filePath.empty()) {
        return;
    }
    
    fs::path path(filePath);
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    // Load asset based on extension
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".bmp") {
        // Texture preview
        auto& textureManager = Asset::TextureManager::GetInstance();
        auto texture = textureManager.LoadTexture(filePath);
        if (texture) {
            RenderTexturePreview(texture.get(), size, true);
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load texture");
        }
    } else if (ext == ".obj" || ext == ".fbx" || ext == ".dae" || ext == ".gltf" || ext == ".glb") {
        // 3D Model preview (enhanced)
        auto mesh = std::make_unique<Asset::MeshAsset>();
        if (mesh->LoadFromFile(filePath)) {
            Render3DModelPreview(mesh.get(), size, true);
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load mesh");
        }
    } else if (ext == ".wav" || ext == ".mp3" || ext == ".ogg") {
        // Audio preview
        auto audioClip = std::make_unique<Asset::AudioClip>();
        if (audioClip->LoadFromFile(filePath)) {
            RenderAudioPreview(audioClip.get(), size, true);
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load audio clip");
        }
    } else if (ext == ".anim" || ext == ".animation") {
        // Animation preview
        RenderAnimationPreview(filePath, size);
    } else if (ext == ".mat" || ext == ".material") {
        // Material preview
        RenderMaterialPreview(filePath, size);
    } else if (ext == ".shader") {
        // Shader preview
        RenderShaderPreview(filePath, size);
    } else if (ext == ".ttf" || ext == ".otf") {
        // Font preview
        RenderFontPreview(filePath, size);
    } else if (ext == ".prefab") {
        // Prefab preview
        RenderPrefabPreview(filePath, size);
    } else if (ext == ".scene" || ext == ".unity") {
        // Scene preview
        RenderScenePreview(filePath, size);
    } else {
        // Generic preview
        ImGui::Text("Preview not available for this asset type");
        ImGui::Text("File: %s", path.filename().string().c_str());
    }
}

bool AssetPreview::SupportsPreview(const std::string& filePath) {
    fs::path path(filePath);
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".bmp" ||
           ext == ".obj" || ext == ".fbx" || ext == ".dae" || ext == ".gltf" || ext == ".glb" ||
           ext == ".wav" || ext == ".mp3" || ext == ".ogg" ||
           ext == ".anim" || ext == ".animation" ||
           ext == ".mat" || ext == ".material" ||
           ext == ".shader" ||
           ext == ".ttf" || ext == ".otf" ||
           ext == ".prefab" ||
           ext == ".scene" || ext == ".unity";
}

void AssetPreview::RenderPrefabPreview(const std::string& prefabPath, const ImVec2& size) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Try to load prefab
    auto prefab = Asset::PrefabManager::GetInstance().LoadPrefab(prefabPath);
    if (!prefab) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Failed to load prefab");
        return;
    }
    
    // Draw prefab hierarchy representation
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x + 10,
                               canvasPos.y - ImGui::GetWindowPos().y + 10));
    
    ImGui::Text("Prefab: %s", prefab->GetName().c_str());
    ImGui::Text("(Prefab preview visualization not yet fully implemented)");
    
    // In a full implementation, would render:
    // - Prefab hierarchy tree
    // - 3D preview of prefab
    // - Component list
}

void AssetPreview::RenderScenePreview(const std::string& scenePath, const ImVec2& size) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = size;
    
    // Draw background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw scene thumbnail representation
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x + 10,
                               canvasPos.y - ImGui::GetWindowPos().y + 10));
    
    ImGui::Text("Scene Preview");
    ImGui::Text("(Scene preview visualization not yet fully implemented)");
    
    // In a full implementation, would render:
    // - Scene thumbnail (rendered view)
    // - Scene statistics (GameObject count, component count)
    // - Scene hierarchy preview
}

} // namespace UI
} // namespace Engine
