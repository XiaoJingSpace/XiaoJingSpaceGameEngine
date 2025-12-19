#include "Gizmos.h"
#include "../../Core/Math/Color.h"
#include "../../Asset/MeshAsset.h"
#include <algorithm>

namespace Engine {
namespace UI {

Math::Color Gizmos::currentColor_ = Math::Color(1.0f, 1.0f, 1.0f, 1.0f); // white
Math::Matrix4d Gizmos::currentMatrix_ = Math::Matrix4d::identity;
std::vector<Gizmos::GizmoCommand> Gizmos::gizmoCommands_;

void Gizmos::SetColor(const Math::Color& color) {
    currentColor_ = color;
}

Math::Color Gizmos::GetColor() {
    return currentColor_;
}

void Gizmos::SetMatrix(const Math::Matrix4d& matrix) {
    currentMatrix_ = matrix;
}

Math::Matrix4d Gizmos::GetMatrix() {
    return currentMatrix_;
}

void Gizmos::DrawLine(const Math::Vector3d& from, const Math::Vector3d& to) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::Line;
    cmd.position = from;
    cmd.size = to; // Using size to store 'to' position
    cmd.color = currentColor_;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawRay(const Math::Vector3d& from, const Math::Vector3d& direction) {
    DrawRay(from, direction, currentColor_);
}

void Gizmos::DrawRay(const Math::Vector3d& from, const Math::Vector3d& direction, const Math::Color& color) {
    Math::Vector3d to = from + direction;
    GizmoCommand cmd;
    cmd.type = GizmoCommand::Line;
    cmd.position = from;
    cmd.size = to;
    cmd.color = color;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawWireSphere(const Math::Vector3d& center, float radius) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::WireSphere;
    cmd.position = center;
    cmd.size = Math::Vector3d(radius, radius, radius);
    cmd.color = currentColor_;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawSphere(const Math::Vector3d& center, float radius) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::Sphere;
    cmd.position = center;
    cmd.size = Math::Vector3d(radius, radius, radius);
    cmd.color = currentColor_;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawWireCube(const Math::Vector3d& center, const Math::Vector3d& size) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::WireCube;
    cmd.position = center;
    cmd.size = size;
    cmd.color = currentColor_;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawCube(const Math::Vector3d& center, const Math::Vector3d& size) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::Cube;
    cmd.position = center;
    cmd.size = size;
    cmd.color = currentColor_;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawWireMesh(Asset::MeshAsset* mesh, const Math::Vector3d& position,
                          const Math::Quaterniond& rotation, const Math::Vector3d& scale) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::WireMesh;
    cmd.position = position;
    cmd.rotation = rotation;
    cmd.size = scale;
    cmd.color = currentColor_;
    cmd.data = mesh;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawMesh(Asset::MeshAsset* mesh, const Math::Vector3d& position,
                      const Math::Quaterniond& rotation, const Math::Vector3d& scale) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::Mesh;
    cmd.position = position;
    cmd.rotation = rotation;
    cmd.size = scale;
    cmd.color = currentColor_;
    cmd.data = mesh;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawIcon(const Math::Vector3d& center, const std::string& name, bool allowScaling) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::Icon;
    cmd.position = center;
    cmd.color = currentColor_;
    // Store name in data (would need proper string storage in real implementation)
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawFrustum(const Math::Vector3d& center, float fov, float maxRange, float minRange, float aspect) {
    GizmoCommand cmd;
    cmd.type = GizmoCommand::Frustum;
    cmd.position = center;
    cmd.size = Math::Vector3d(fov, maxRange, minRange);
    cmd.color = currentColor_;
    gizmoCommands_.push_back(cmd);
}

void Gizmos::DrawGUITexture(const Math::Vector3d& screenPos, const Math::Vector3d& size) {
    // TODO: Implement GUI texture drawing
}

void Gizmos::Clear() {
    gizmoCommands_.clear();
}

} // namespace UI
} // namespace Engine
