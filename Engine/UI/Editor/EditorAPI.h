#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace Engine {
    class Scene;
}

namespace Engine {
namespace UI {

// Forward declarations
struct GameObjectHandle;

/**
 * @brief Component handle (opaque pointer to Component)
 */
struct ComponentHandle {
    void* ptr = nullptr;
    
    ComponentHandle() = default;
    explicit ComponentHandle(void* p) : ptr(p) {}
    
    bool operator==(const ComponentHandle& other) const {
        return ptr == other.ptr;
    }
    
    bool operator!=(const ComponentHandle& other) const {
        return ptr != other.ptr;
    }
    
    bool IsValid() const {
        return ptr != nullptr;
    }
};

/**
 * @brief Engine API for UI layer
 * 
 * This API provides read-only and controlled write access to engine data.
 * UI layer should ONLY use this API, never directly access Core data structures.
 */
class EditorAPI {
public:
    // Entity/GameObject handles (opaque IDs)
    using EntityID = uint64_t;
    
    /**
     * @brief GameObject information for UI display
     */
    struct GameObjectInfo {
        EntityID entityId;
        std::string name;
        bool active;
        EntityID parentId;  // 0 if no parent
        std::vector<EntityID> children;
    };
    
    /**
     * @brief Component information for UI display
     */
    struct ComponentInfo {
        ComponentHandle handle;
        std::string typeName;
        bool enabled;
    };
    
    /**
     * @brief Transform data (read-only for UI)
     */
    struct TransformInfo {
        double position[3];
        double rotation[4];  // quaternion (x, y, z, w)
        double scale[3];
    };
    
    // ========== Scene API ==========
    
    /**
     * @brief Get all root GameObjects in the current scene
     */
    static std::vector<GameObjectInfo> GetRootGameObjects();
    
    /**
     * @brief Get GameObject info by EntityID
     */
    static GameObjectInfo GetGameObjectInfo(EntityID entityId);
    
    /**
     * @brief Get children of a GameObject
     */
    static std::vector<GameObjectInfo> GetGameObjectChildren(EntityID entityId);
    
    // ========== Selection API ==========
    
    /**
     * @brief Get currently selected GameObject (if any)
     */
    static EntityID GetSelectedGameObject();
    
    /**
     * @brief Set selected GameObject (called by UI)
     */
    static void SetSelectedGameObject(EntityID entityId);
    
    /**
     * @brief Clear selection
     */
    static void ClearSelection();
    
    // ========== Component API ==========
    
    /**
     * @brief Get all components attached to a GameObject
     */
    static std::vector<ComponentInfo> GetGameObjectComponents(EntityID entityId);
    
    /**
     * @brief Get Transform component data
     */
    static TransformInfo GetTransformInfo(EntityID entityId);
    
    // ========== Property Editing API ==========
    
    /**
     * @brief Set GameObject name
     */
    static void SetGameObjectName(EntityID entityId, const std::string& name);
    
    /**
     * @brief Set GameObject active state
     */
    static void SetGameObjectActive(EntityID entityId, bool active);
    
    /**
     * @brief Set Transform position
     */
    static void SetTransformPosition(EntityID entityId, double x, double y, double z);
    
    /**
     * @brief Set Transform rotation (Euler angles in degrees)
     */
    static void SetTransformRotation(EntityID entityId, double x, double y, double z);
    
    /**
     * @brief Set Transform scale
     */
    static void SetTransformScale(EntityID entityId, double x, double y, double z);
    
    // ========== Component Management API ==========
    
    /**
     * @brief Add component to GameObject (by type name)
     */
    static ComponentHandle AddComponent(EntityID entityId, const std::string& componentType);
    
    /**
     * @brief Remove component from GameObject
     */
    static void RemoveComponent(EntityID entityId, ComponentHandle componentHandle);
    
    /**
     * @brief Get available component types (for Add Component menu)
     */
    static std::vector<std::string> GetAvailableComponentTypes();
    
    // ========== Hierarchy API ==========
    
    /**
     * @brief Set parent of a GameObject
     */
    static void SetParent(EntityID childId, EntityID parentId);
    
    /**
     * @brief Remove parent (make root)
     */
    static void RemoveParent(EntityID entityId);
    
    /**
     * @brief Center GameObject on its children (calculate bounds and center)
     */
    static void CenterOnChildren(EntityID entityId);
    
    // ========== Creation/Destruction API ==========
    
    /**
     * @brief Create a new GameObject
     */
    static EntityID CreateGameObject(const std::string& name);
    
    /**
     * @brief Destroy a GameObject
     */
    static void DestroyGameObject(EntityID entityId);
    
    /**
     * @brief Duplicate a GameObject
     */
    static EntityID DuplicateGameObject(EntityID entityId);
    
    // ========== Scene Management API ==========
    
    /**
     * @brief Set the current active scene (called by EditorUI)
     * This allows EditorAPI to access scene data without modifying Core
     */
    static void SetCurrentScene(Scene* scene);
    
    /**
     * @brief Get the current active scene
     */
    static Scene* GetCurrentScene();
};

} // namespace UI
} // namespace Engine
