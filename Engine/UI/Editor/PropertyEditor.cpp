#include "PropertyEditor.h"
#include "InspectorPanel.h"
#include "../../Systems/Rendering/Camera.h"
#include "../../Systems/Rendering/Light.h"
#include "../../Systems/Rendering/MeshRenderer.h"
#include "../../Systems/Physics/Rigidbody.h"
#include "../../Systems/Physics/Collider.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Asset/AssetManager.h"
#include "../../Asset/Material.h"
#include "../../Asset/ShaderAsset.h"
#include "../../Asset/TextureAsset.h"
#include "../../Core/Component/ComponentSerializer.h"
#include "../../Core/Log.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <vector>
#include <string>

namespace Engine {
namespace UI {

void PropertyEditor::RenderComponentProperties(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId) {
    // Get GameObject and component
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        return;
    }
    
    Component* component = static_cast<Component*>(componentInfo.handle.ptr);
    if (!component) {
        return;
    }
    
    // Render properties based on component type
    const std::string& typeName = componentInfo.typeName;
    
    if (typeName == "Camera") {
        RenderCameraProperties(component, entityId);
    } else if (typeName == "Light") {
        RenderLightProperties(component, entityId);
    } else if (typeName == "MeshRenderer") {
        RenderMeshRendererProperties(component, entityId);
    } else if (typeName == "Rigidbody") {
        RenderRigidbodyProperties(component, entityId);
    } else if (typeName.find("Collider") != std::string::npos) {
        RenderColliderProperties(component, entityId, typeName);
    } else {
        // Generic component - show basic info
        ImGui::Text("Component Type: %s", typeName.c_str());
        ImGui::Text("Enabled: %s", componentInfo.enabled ? "Yes" : "No");
    }
}

void PropertyEditor::RenderCameraProperties(Component* component, EntityID entityId) {
    auto* camera = dynamic_cast<Systems::Rendering::Camera*>(component);
    if (!camera) {
        return;
    }
    
    // Projection Type (enum dropdown)
    int projectionType = static_cast<int>(camera->GetProjectionType());
    const char* projectionTypes[] = { "Perspective", "Orthographic" };
    if (RenderEnumProperty("Projection", &projectionType, projectionTypes, 2)) {
        camera->SetProjectionType(static_cast<Systems::Rendering::Camera::ProjectionType>(projectionType));
    }
    
    if (projectionType == 0) {
        // Perspective
        float fov = camera->GetFieldOfView();
        if (ImGui::DragFloat("Field of View", &fov, 1.0f, 1.0f, 179.0f)) {
            camera->SetFieldOfView(fov);
        }
    } else {
        // Orthographic
        float size = camera->GetOrthographicSize();
        if (ImGui::DragFloat("Size", &size, 0.1f, 0.1f, 100.0f)) {
            camera->SetOrthographicSize(size);
        }
    }
    
    // Clipping Planes
    float nearPlane = camera->GetNearPlane();
    float farPlane = camera->GetFarPlane();
    
    if (ImGui::DragFloat("Near", &nearPlane, 0.1f, 0.01f, farPlane - 0.1f)) {
        camera->SetNearPlane(nearPlane);
    }
    
    if (ImGui::DragFloat("Far", &farPlane, 1.0f, nearPlane + 0.1f, 10000.0f)) {
        camera->SetFarPlane(farPlane);
    }
    
    // Depth
    int depth = camera->GetDepth();
    if (ImGui::InputInt("Depth", &depth)) {
        camera->SetDepth(depth);
    }
}

void PropertyEditor::RenderLightProperties(Component* component, EntityID entityId) {
    auto* light = dynamic_cast<Systems::Rendering::Light*>(component);
    if (!light) {
        return;
    }
    
    // Light Type (enum dropdown)
    int lightType = static_cast<int>(light->GetType());
    const char* lightTypes[] = { "Directional", "Point", "Spot" };
    if (RenderEnumProperty("Type", &lightType, lightTypes, 3)) {
        light->SetType(static_cast<Systems::Rendering::Light::LightType>(lightType));
    }
    
    // Color (enhanced color picker)
    float r, g, b, a;
    light->GetColor(r, g, b, a);
    float color[4] = { r, g, b, a };
    if (RenderColorProperty("Color", &color[0], &color[1], &color[2], &color[3], true)) {
        light->SetColor(color[0], color[1], color[2], color[3]);
    }
    
    // Intensity
    float intensity = light->GetIntensity();
    if (ImGui::DragFloat("Intensity", &intensity, 0.1f, 0.0f, 10.0f)) {
        light->SetIntensity(intensity);
    }
    
    // Range (for Point and Spot lights)
    if (lightType != 0) { // Not Directional
        float range = light->GetRange();
        if (ImGui::DragFloat("Range", &range, 0.1f, 0.1f, 1000.0f)) {
            light->SetRange(range);
        }
    }
    
    // Spot Angle (for Spot lights only)
    if (lightType == 2) { // Spot
        float spotAngle = light->GetSpotAngle();
        if (ImGui::DragFloat("Spot Angle", &spotAngle, 1.0f, 1.0f, 179.0f)) {
            light->SetSpotAngle(spotAngle);
        }
    }
    
    // Shadows
    bool shadows = light->GetShadows();
    if (ImGui::Checkbox("Shadows", &shadows)) {
        light->SetShadows(shadows);
    }
}

void PropertyEditor::RenderMeshRendererProperties(Component* component, EntityID entityId) {
    auto* meshRenderer = dynamic_cast<Systems::Rendering::MeshRenderer*>(component);
    if (!meshRenderer) {
        return;
    }
    
    // Enabled
    bool enabled = meshRenderer->GetEnabled();
    if (ImGui::Checkbox("Enabled", &enabled)) {
        meshRenderer->SetEnabled(enabled);
    }
    
    // Mesh (with drag-drop support)
    ImGui::Text("Mesh:");
    ImGui::SameLine();
    auto* mesh = meshRenderer->GetMesh();
    if (mesh) {
        ImGui::Text("%s", mesh->GetName().c_str());
    } else {
        ImGui::TextDisabled("None");
    }
    
    // Drag-drop target for Mesh
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH")) {
            const char* pathStr = static_cast<const char*>(payload->Data);
            std::string assetPath(pathStr);
            
            // Load mesh asset
            auto asset = Asset::AssetManager::GetInstance().LoadAsset<Asset::MeshAsset>(assetPath);
            if (asset) {
                meshRenderer->SetMesh(asset.get());
                Core::Log::InfoFmt("Set mesh: %s", assetPath.c_str());
            }
        }
        ImGui::EndDragDropTarget();
    }
    
    // Material (with drag-drop support)
    ImGui::Text("Material:");
    ImGui::SameLine();
    auto* material = meshRenderer->GetMaterial();
    if (material) {
        ImGui::Text("%s", material->GetName().c_str());
    } else {
        ImGui::TextDisabled("None");
    }
    
    // Drag-drop target for Material
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH")) {
            const char* pathStr = static_cast<const char*>(payload->Data);
            std::string assetPath(pathStr);
            
            // Load material asset
            auto asset = Asset::AssetManager::GetInstance().LoadAsset(assetPath);
            if (asset) {
                auto* materialAsset = dynamic_cast<Asset::Material*>(asset.get());
                if (materialAsset) {
                    meshRenderer->SetMaterial(materialAsset);
                    Core::Log::InfoFmt("Set material: %s", assetPath.c_str());
                }
            }
        }
        ImGui::EndDragDropTarget();
    }
    
    // Render material properties if material is assigned
    if (material) {
        ImGui::Separator();
        ImGui::Text("Material Properties");
        RenderMaterialProperties(material);
    }
}

void PropertyEditor::RenderRigidbodyProperties(Component* component, EntityID entityId) {
    auto* rigidbody = dynamic_cast<Systems::Physics::Rigidbody*>(component);
    if (!rigidbody) {
        return;
    }
    
    // Mass
    double mass = rigidbody->GetMass();
    if (ImGui::InputDouble("Mass", &mass, 0.1, 1.0, "%.2f")) {
        if (mass > 0.0) {
            rigidbody->SetMass(mass);
        }
    }
    
    // Use Gravity
    bool useGravity = rigidbody->GetUseGravity();
    if (ImGui::Checkbox("Use Gravity", &useGravity)) {
        rigidbody->SetUseGravity(useGravity);
    }
    
    // Is Kinematic
    bool isKinematic = rigidbody->GetIsKinematic();
    if (ImGui::Checkbox("Is Kinematic", &isKinematic)) {
        rigidbody->SetIsKinematic(isKinematic);
    }
}

void PropertyEditor::RenderColliderProperties(Component* component, EntityID entityId, const std::string& colliderType) {
    auto* collider = dynamic_cast<Systems::Physics::Collider*>(component);
    if (!collider) {
        return;
    }
    
    // Is Trigger
    bool isTrigger = collider->GetIsTrigger();
    if (ImGui::Checkbox("Is Trigger", &isTrigger)) {
        collider->SetIsTrigger(isTrigger);
    }
    
    // Enabled
    bool enabled = collider->GetEnabled();
    if (ImGui::Checkbox("Enabled", &enabled)) {
        collider->SetEnabled(enabled);
    }
    
    // Center
    auto center = collider->GetCenter();
    double centerValues[3] = { center.x, center.y, center.z };
    if (ImGui::InputDouble3("Center", centerValues, "%.2f")) {
        collider->SetCenter(Math::Vector3d(centerValues[0], centerValues[1], centerValues[2]));
    }
    
    // Material (read-only for now)
    auto& material = collider->GetMaterial();
    ImGui::Text("Friction: %.2f", material.friction);
    ImGui::Text("Bounciness: %.2f", material.bounciness);
}

bool PropertyEditor::RenderArrayProperty(const char* label, void* arrayPtr, size_t elementSize, size_t count,
                                         std::function<void(size_t index, void* element)> renderElement,
                                         std::function<void(size_t index)> addElement,
                                         std::function<void(size_t index)> removeElement) {
    bool changed = false;
    
    ImGui::PushID(label);
    
    // Array header with count
    bool open = ImGui::TreeNodeEx(label, ImGuiTreeNodeFlags_DefaultOpen, "%s (%zu)", label, count);
    
    if (open) {
        ImGui::Indent();
        
        // Render each element
        for (size_t i = 0; i < count; ++i) {
            ImGui::PushID(static_cast<int>(i));
            
            // Element index label
            ImGui::Text("Element %zu", i);
            ImGui::SameLine();
            
            // Remove button
            if (ImGui::SmallButton("-")) {
                if (removeElement) {
                    removeElement(i);
                    changed = true;
                }
            }
            
            ImGui::SameLine();
            
            // Render element
            void* element = static_cast<char*>(arrayPtr) + (i * elementSize);
            if (renderElement) {
                renderElement(i, element);
            }
            
            ImGui::PopID();
        }
        
        // Add button
        if (ImGui::Button("+ Add Element")) {
            if (addElement) {
                addElement(count);
                changed = true;
            }
        }
        
        ImGui::Unindent();
        ImGui::TreePop();
    }
    
    ImGui::PopID();
    return changed;
}

bool PropertyEditor::RenderObjectReference(const char* label, EntityID* referenceId, const char* typeFilter) {
    bool changed = false;
    
    ImGui::Text("%s:", label);
    ImGui::SameLine();
    
    // Display current reference
    if (*referenceId != 0) {
        auto transformInfo = EditorAPI::GetTransformInfo(*referenceId);
        std::string name = transformInfo.name;
        ImGui::Text("%s", name.c_str());
    } else {
        ImGui::TextDisabled("None");
    }
    
    // Drag-drop target
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT")) {
            EntityID droppedId = *static_cast<EntityID*>(payload->Data);
            if (droppedId != 0) {
                *referenceId = droppedId;
                changed = true;
            }
        }
        ImGui::EndDragDropTarget();
    }
    
    // Clear button
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear")) {
        *referenceId = 0;
        changed = true;
    }
    
    return changed;
}

bool PropertyEditor::RenderEnumProperty(const char* label, int* value, const char* const* items, int itemCount) {
    return ImGui::Combo(label, value, items, itemCount);
}

bool PropertyEditor::RenderColorProperty(const char* label, float* r, float* g, float* b, float* a, bool showAlpha) {
    float color[4] = { *r, *g, *b, a ? *a : 1.0f };
    bool changed = false;
    
    if (showAlpha && a) {
        changed = ImGui::ColorEdit4(label, color, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview);
    } else {
        changed = ImGui::ColorEdit3(label, color);
    }
    
    if (changed) {
        *r = color[0];
        *g = color[1];
        *b = color[2];
        if (a) {
            *a = color[3];
        }
    }
    
    return changed;
}

bool PropertyEditor::RenderTagProperty(const char* label, std::string* tag) {
    bool changed = false;
    
    // Common Unity tags
    static const char* commonTags[] = {
        "Untagged", "Respawn", "Finish", "EditorOnly", "MainCamera",
        "Player", "GameController", "UI", "Water", "Ground"
    };
    static int tagCount = sizeof(commonTags) / sizeof(commonTags[0]);
    
    // Find current tag index
    int currentIndex = 0;
    for (int i = 0; i < tagCount; ++i) {
        if (*tag == commonTags[i]) {
            currentIndex = i;
            break;
        }
    }
    
    // Combo box for tag selection
    if (ImGui::Combo(label, &currentIndex, commonTags, tagCount)) {
        *tag = commonTags[currentIndex];
        changed = true;
    }
    
    // Allow custom tag input
    ImGui::SameLine();
    if (ImGui::SmallButton("...")) {
        ImGui::OpenPopup("TagInput");
    }
    
    if (ImGui::BeginPopup("TagInput")) {
        char buffer[256];
        strncpy_s(buffer, tag->c_str(), sizeof(buffer) - 1);
        buffer[sizeof(buffer) - 1] = '\0';
        
        if (ImGui::InputText("Custom Tag", buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue)) {
            *tag = std::string(buffer);
            changed = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    
    return changed;
}

bool PropertyEditor::RenderLayerProperty(const char* label, int* layer) {
    // Common Unity layers (0-31)
    static const char* layerNames[] = {
        "Default", "TransparentFX", "Ignore Raycast", "", "Water",
        "UI", "", "", "", "", "", "", "", "", "", "",
        "", "", "", "", "", "", "", "", "", "", "", "", "", "", "", ""
    };
    
    // Clamp layer to valid range
    if (*layer < 0) *layer = 0;
    if (*layer > 31) *layer = 31;
    
    // Combo box for layer selection
    int currentLayer = *layer;
    if (ImGui::Combo(label, &currentLayer, layerNames, 32)) {
        *layer = currentLayer;
        return true;
    }
    
    // Also allow direct input
    return ImGui::InputInt(label, layer);
}

bool PropertyEditor::RenderAssetReference(const char* label, std::string* assetPath, const char* assetType) {
    bool changed = false;
    
    ImGui::Text("%s:", label);
    ImGui::SameLine();
    
    // Display current asset path
    if (!assetPath->empty()) {
        // Show filename only
        std::filesystem::path path(*assetPath);
        ImGui::Text("%s", path.filename().string().c_str());
    } else {
        ImGui::TextDisabled("None");
    }
    
    // Drag-drop target
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH")) {
            const char* pathStr = static_cast<const char*>(payload->Data);
            *assetPath = std::string(pathStr);
            changed = true;
        }
        ImGui::EndDragDropTarget();
    }
    
    // Clear button
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear")) {
        *assetPath = "";
        changed = true;
    }
    
    return changed;
}

std::string PropertyEditor::SerializeComponent(Component* component) {
    if (!component) {
        return "";
    }
    
    Serialization::JSONSerializer serializer;
    if (Core::ComponentSerializer::SerializeComponent(component, serializer)) {
        return serializer.GetJSONString();
    }
    
    return "";
}

Component* PropertyEditor::DeserializeComponent(Core::GameObject* gameObject, const std::string& componentType, const std::string& jsonData) {
    if (!gameObject || jsonData.empty()) {
        return nullptr;
    }
    
    Serialization::JSONDeserializer deserializer(jsonData);
    return Core::ComponentSerializer::DeserializeComponent(gameObject, componentType, deserializer);
}

void PropertyEditor::RenderMaterialProperties(Asset::Material* material) {
    if (!material) return;
    
    // Material preview (top)
    ImGui::Text("Preview");
    ImVec2 previewSize = ImVec2(ImGui::GetContentRegionAvail().x, 150);
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    
    // Draw preview background
    ImU32 bgColor = IM_COL32(30, 30, 30, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + previewSize.x, canvasPos.y + previewSize.y), bgColor);
    
    // Draw preview sphere/object (would render actual material in full implementation)
    ImVec2 center(canvasPos.x + previewSize.x * 0.5f, canvasPos.y + previewSize.y * 0.5f);
    float radius = std::min(previewSize.x, previewSize.y) * 0.3f;
    
    // In full implementation, would render material preview using RenderTexture
    // For now, draw a placeholder sphere
    drawList->AddCircleFilled(center, radius, IM_COL32(150, 150, 150, 255));
    drawList->AddCircle(center, radius, IM_COL32(255, 255, 255, 255), 0, 2.0f);
    
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x,
                               canvasPos.y - ImGui::GetWindowPos().y + previewSize.y + 5));
    
    ImGui::Separator();
    ImGui::Spacing();
    
    // Shader selection
    ImGui::Text("Shader:");
    ImGui::SameLine();
    auto* shader = material->shader();
    if (shader) {
        ImGui::Text("%s", shader->GetName().c_str());
        if (ImGui::IsItemClicked()) {
            // Would open shader picker
        }
    } else {
        ImGui::TextDisabled("None");
        if (ImGui::Button("Select Shader...")) {
            // Would open shader picker
        }
    }
    
    ImGui::Spacing();
    
    if (!shader) {
        ImGui::TextDisabled("No shader assigned");
        return;
    }
    
    // Render state
    ImGui::Text("Render State");
    ImGui::Separator();
    
    // Cull Mode
    int cullMode = static_cast<int>(material->GetCullMode());
    const char* cullModes[] = { "Off", "Front", "Back", "Both" };
    if (ImGui::Combo("Cull Mode", &cullMode, cullModes, IM_ARRAYSIZE(cullModes))) {
        material->SetCullMode(static_cast<Renderer::CullMode>(cullMode));
    }
    
    // Blend Mode
    int blendMode = static_cast<int>(material->GetBlendMode());
    const char* blendModes[] = { "Opaque", "Cutout", "Transparent", "Additive", "Multiply" };
    if (ImGui::Combo("Blend Mode", &blendMode, blendModes, IM_ARRAYSIZE(blendModes))) {
        material->SetBlendMode(static_cast<Asset::Material::BlendMode>(blendMode));
    }
    
    // Render Queue
    int renderQueue = material->GetRenderQueue();
    if (ImGui::DragInt("Render Queue", &renderQueue, 1, 0, 5000)) {
        material->SetRenderQueue(renderQueue);
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Shader Keywords
    ImGui::Text("Shader Keywords");
    const auto& keywords = material->GetShaderKeywords();
    for (const auto& keyword : keywords) {
        ImGui::BulletText("%s", keyword.c_str());
    }
    if (ImGui::Button("Add Keyword")) {
        static char keywordBuffer[256] = "";
        if (ImGui::BeginPopupModal("AddKeyword", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::InputText("Keyword", keywordBuffer, sizeof(keywordBuffer));
            if (ImGui::Button("Add")) {
                if (strlen(keywordBuffer) > 0) {
                    material->EnableKeyword(keywordBuffer);
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        if (ImGui::IsItemClicked()) {
            ImGui::OpenPopup("AddKeyword");
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Render shader properties
    ImGui::Text("Properties");
    ImGui::Separator();
    const auto& properties = shader->GetProperties();
    
    if (properties.empty()) {
        ImGui::Text("No shader properties");
        return;
    }
    
    // Render each property
    for (const auto& prop : properties) {
        std::string label = prop.displayName.empty() ? prop.name : prop.displayName;
        
        switch (prop.type) {
            case Asset::ShaderAsset::PropertyType::Float: {
                float value = material->GetFloat(prop.name);
                if (ImGui::DragFloat(label.c_str(), &value, 0.01f)) {
                    material->SetFloat(prop.name, value);
                }
                break;
            }
            case Asset::ShaderAsset::PropertyType::Int: {
                int value = material->GetInt(prop.name);
                if (ImGui::DragInt(label.c_str(), &value)) {
                    material->SetInt(prop.name, value);
                }
                break;
            }
            case Asset::ShaderAsset::PropertyType::Vector: {
                // Material stores Vector properties as Vector3d
                // For Vector4 properties, we'll use Vector3d (x,y,z) and allow editing w separately if needed
                Math::Vector3d value = material->GetVector(prop.name);
                float vec[3] = { static_cast<float>(value.x), static_cast<float>(value.y), static_cast<float>(value.z) };
                if (ImGui::DragFloat3(label.c_str(), vec, 0.01f)) {
                    material->SetVector(prop.name, Math::Vector3d(vec[0], vec[1], vec[2]));
                }
                break;
            }
            case Asset::ShaderAsset::PropertyType::Color: {
                Asset::Color color = material->GetColor(prop.name);
                float col[4] = { color.r, color.g, color.b, color.a };
                if (ImGui::ColorEdit4(label.c_str(), col)) {
                    material->SetColor(prop.name, Asset::Color(col[0], col[1], col[2], col[3]));
                }
                break;
            }
            case Asset::ShaderAsset::PropertyType::Texture2D:
            case Asset::ShaderAsset::PropertyType::Texture3D:
            case Asset::ShaderAsset::PropertyType::TextureCube:
            case Asset::ShaderAsset::PropertyType::Texture2DArray: {
                ImGui::Text("%s:", label.c_str());
                ImGui::SameLine();
                auto* texture = material->GetTexture(prop.name);
                if (texture) {
                    ImGui::Text("%s", texture->GetName().c_str());
                } else {
                    ImGui::TextDisabled("None");
                }
                
                // Drag-drop target
                if (ImGui::BeginDragDropTarget()) {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH")) {
                        const char* pathStr = static_cast<const char*>(payload->Data);
                        std::string assetPath(pathStr);
                        auto asset = Asset::AssetManager::GetInstance().LoadAsset(assetPath);
                        if (asset) {
                            auto* textureAsset = dynamic_cast<Asset::TextureAsset*>(asset.get());
                            if (textureAsset) {
                                material->SetTexture(prop.name, textureAsset);
                            }
                        }
                    }
                    ImGui::EndDragDropTarget();
                }
                break;
            }
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Render state settings
    ImGui::Text("Render State");
    
    // Cull mode
    int cullMode = static_cast<int>(material->GetCullMode());
    const char* cullModes[] = { "Off", "Front", "Back", "FrontAndBack" };
    if (ImGui::Combo("Cull Mode", &cullMode, cullModes, IM_ARRAYSIZE(cullModes))) {
        material->SetCullMode(static_cast<Renderer::CullMode>(cullMode));
    }
    
    // Blend mode
    int blendMode = static_cast<int>(material->GetBlendMode());
    const char* blendModes[] = { "Opaque", "Cutout", "Transparent", "Additive", "Multiply" };
    if (ImGui::Combo("Blend Mode", &blendMode, blendModes, IM_ARRAYSIZE(blendModes))) {
        material->SetBlendMode(static_cast<Asset::Material::BlendMode>(blendMode));
    }
    
    // Render queue
    int renderQueue = material->GetRenderQueue();
    if (ImGui::DragInt("Render Queue", &renderQueue, 1, 0, 5000)) {
        material->SetRenderQueue(renderQueue);
    }
    
    // Shader keywords
    ImGui::Spacing();
    ImGui::Text("Shader Keywords");
    const auto& keywords = material->GetShaderKeywords();
    for (const auto& keyword : keywords) {
        bool enabled = true;
        if (ImGui::Checkbox(keyword.c_str(), &enabled)) {
            if (enabled) {
                material->EnableKeyword(keyword);
            } else {
                material->DisableKeyword(keyword);
            }
        }
    }
}

} // namespace UI
} // namespace Engine
