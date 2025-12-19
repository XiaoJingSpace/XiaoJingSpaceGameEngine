#pragma once

#include "../../Core/Math/Vector3d.h"
#include "../../Core/Math/Quaterniond.h"
#include "../../Core/Math/Matrix4d.h"
#include "../../Core/Math/Color.h"
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Gizmos
 * 
 * Unity-style Gizmos drawing system
 * Similar to Unity's Gizmos class
 */
class Gizmos {
public:
    /**
     * @brief Set color for gizmos
     */
    static void SetColor(const Math::Color& color);
    
    /**
     * @brief Get current color
     */
    static Math::Color GetColor();
    
    /**
     * @brief Set matrix for gizmos
     */
    static void SetMatrix(const Math::Matrix4d& matrix);
    
    /**
     * @brief Get current matrix
     */
    static Math::Matrix4d GetMatrix();
    
    /**
     * @brief Draw a line
     */
    static void DrawLine(const Math::Vector3d& from, const Math::Vector3d& to);
    
    /**
     * @brief Draw a ray
     */
    static void DrawRay(const Math::Vector3d& from, const Math::Vector3d& direction);
    
    /**
     * @brief Draw a wire sphere
     */
    static void DrawWireSphere(const Math::Vector3d& center, float radius);
    
    /**
     * @brief Draw a sphere
     */
    static void DrawSphere(const Math::Vector3d& center, float radius);
    
    /**
     * @brief Draw a wire cube
     */
    static void DrawWireCube(const Math::Vector3d& center, const Math::Vector3d& size);
    
    /**
     * @brief Draw a cube
     */
    static void DrawCube(const Math::Vector3d& center, const Math::Vector3d& size);
    
    /**
     * @brief Draw a wire mesh
     */
    static void DrawWireMesh(class Asset::MeshAsset* mesh, const Math::Vector3d& position, 
                             const Math::Quaterniond& rotation, const Math::Vector3d& scale);
    
    /**
     * @brief Draw a mesh
     */
    static void DrawMesh(class Asset::MeshAsset* mesh, const Math::Vector3d& position,
                         const Math::Quaterniond& rotation, const Math::Vector3d& scale);
    
    /**
     * @brief Draw an icon
     */
    static void DrawIcon(const Math::Vector3d& center, const std::string& name, bool allowScaling = true);
    
    /**
     * @brief Draw a frustum
     */
    static void DrawFrustum(const Math::Vector3d& center, float fov, float maxRange, float minRange, float aspect);
    
    /**
     * @brief Draw a GUI texture
     */
    static void DrawGUITexture(const Math::Vector3d& screenPos, const Math::Vector3d& size);
    
    /**
     * @brief Draw a ray
     */
    static void DrawRay(const Math::Vector3d& from, const Math::Vector3d& direction, const Math::Color& color);
    
    /**
     * @brief Clear all gizmos
     */
    static void Clear();

private:
    static Math::Color currentColor_;
    static Math::Matrix4d currentMatrix_;
    
    // Gizmo drawing commands (for deferred rendering)
    struct GizmoCommand {
        enum Type {
            Line,
            Sphere,
            WireSphere,
            Cube,
            WireCube,
            Mesh,
            WireMesh,
            Icon,
            Frustum
        };
        
        Type type;
        Math::Vector3d position;
        Math::Vector3d size;
        Math::Quaterniond rotation;
        Math::Color color;
        void* data = nullptr; // For mesh, texture, etc.
    };
    
    static std::vector<GizmoCommand> gizmoCommands_;
    
    friend class SceneViewPanel;
};

} // namespace UI
} // namespace Engine
