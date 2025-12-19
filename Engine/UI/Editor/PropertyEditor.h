#pragma once

#include "EditorAPI.h"
#include "../../Core/Component/Component.h"
#include <string>
#include <functional>

namespace Engine {
namespace UI {

/**
 * @brief Property Editor
 * 
 * Provides property editing for components in Inspector
 */
class PropertyEditor {
public:
    /**
     * @brief Render component properties
     */
    static void RenderComponentProperties(const EditorAPI::ComponentInfo& componentInfo, EntityID entityId);
    
    /**
     * @brief Render array/list property
     */
    static bool RenderArrayProperty(const char* label, void* arrayPtr, size_t elementSize, size_t count,
                                     std::function<void(size_t index, void* element)> renderElement,
                                     std::function<void(size_t index)> addElement,
                                     std::function<void(size_t index)> removeElement);
    
    /**
     * @brief Render object reference property (with drag-drop support)
     */
    static bool RenderObjectReference(const char* label, EntityID* referenceId, const char* typeFilter = nullptr);
    
    /**
     * @brief Render enum dropdown
     */
    static bool RenderEnumProperty(const char* label, int* value, const char* const* items, int itemCount);
    
    /**
     * @brief Render color picker
     */
    static bool RenderColorProperty(const char* label, float* r, float* g, float* b, float* a = nullptr, bool showAlpha = true);
    
    /**
     * @brief Render tag selector
     */
    static bool RenderTagProperty(const char* label, std::string* tag);
    
    /**
     * @brief Render layer selector
     */
    static bool RenderLayerProperty(const char* label, int* layer);
    
    /**
     * @brief Render asset reference property (with drag-drop support)
     */
    static bool RenderAssetReference(const char* label, std::string* assetPath, const char* assetType = nullptr);
    
    /**
     * @brief Serialize component to JSON string
     */
    static std::string SerializeComponent(Component* component);
    
    /**
     * @brief Deserialize component from JSON string
     */
    static Component* DeserializeComponent(Core::GameObject* gameObject, const std::string& componentType, const std::string& jsonData);
    
private:
    /**
     * @brief Render Camera component properties
     */
    static void RenderCameraProperties(Component* component, EntityID entityId);
    
    /**
     * @brief Render Light component properties
     */
    static void RenderLightProperties(Component* component, EntityID entityId);
    
    /**
     * @brief Render MeshRenderer component properties
     */
    static void RenderMeshRendererProperties(Component* component, EntityID entityId);
    
    /**
     * @brief Render Rigidbody component properties
     */
    static void RenderRigidbodyProperties(Component* component, EntityID entityId);
    
    /**
     * @brief Render Collider component properties
     */
    static void RenderColliderProperties(Component* component, EntityID entityId, const std::string& colliderType);
    
    /**
     * @brief Render Material properties (enhanced)
     */
    static void RenderMaterialProperties(Asset::Material* material);
};

} // namespace UI
} // namespace Engine
