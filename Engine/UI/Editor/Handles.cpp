#include "Handles.h"
#include "../../Core/Math/Math.h"
#include "../../Core/Math/Rect.h"
#include "../../Systems/Input/Input.h"
#include "../../Systems/Input/InputManager.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <cmath>
#include <algorithm>

namespace Engine {
namespace UI {

// Static state
Math::Color Handles::currentColor_ = Math::Color(1.0f, 1.0f, 1.0f, 1.0f);
Math::Matrix4d Handles::currentMatrix_ = Math::Matrix4d::identity;
std::vector<Math::Matrix4d> Handles::matrixStack_;
Math::Matrix4d Handles::viewMatrix_ = Math::Matrix4d::identity;
Math::Matrix4d Handles::projMatrix_ = Math::Matrix4d::identity;
int Handles::viewportX_ = 0;
int Handles::viewportY_ = 0;
int Handles::viewportWidth_ = 0;
int Handles::viewportHeight_ = 0;

// Mouse interaction state
bool Handles::isDragging_ = false;
int Handles::activeHandleAxis_ = -1;
Math::Vector3d Handles::dragStartPos_ = Math::Vector3d::zero;
Math::Vector3d Handles::dragStartWorldPos_ = Math::Vector3d::zero;

void Handles::SetColor(const Math::Color& color) {
    currentColor_ = color;
}

Math::Color Handles::GetColor() {
    return currentColor_;
}

bool Handles::PositionHandle(Math::Vector3d& position, const Math::Quaterniond& rotation) {
    // Get view and projection matrices
    Math::Matrix4d viewProj = projMatrix_ * viewMatrix_;
    
    // Transform position to handle space
    Math::Vector3d handlePos = currentMatrix_.transformPoint(position);
    
    // Get axis directions in world space
    Math::Vector3d axisX = rotation.rotate(Math::Vector3d::right);
    Math::Vector3d axisY = rotation.rotate(Math::Vector3d::up);
    Math::Vector3d axisZ = rotation.rotate(Math::Vector3d::forward);
    
    // Calculate handle size (screen-space size)
    Math::Vector3d screenPos = WorldToScreen(handlePos);
    float handleSize = 50.0f; // Pixels
    
    bool changed = false;
    double deltaX = 0.0, deltaY = 0.0, deltaZ = 0.0;
    
    // Handle X axis
    if (HandleAxisInteraction(handlePos, axisX, deltaX, handleSize)) {
        position.x += deltaX;
        changed = true;
    }
    
    // Handle Y axis
    if (HandleAxisInteraction(handlePos, axisY, deltaY, handleSize)) {
        position.y += deltaY;
        changed = true;
    }
    
    // Handle Z axis
    if (HandleAxisInteraction(handlePos, axisZ, deltaZ, handleSize)) {
        position.z += deltaZ;
        changed = true;
    }
    
    // Draw position handle
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (drawList) {
        // Draw axes
        Math::Vector3d endX = handlePos + axisX * 1.0;
        Math::Vector3d endY = handlePos + axisY * 1.0;
        Math::Vector3d endZ = handlePos + axisZ * 1.0;
        
        Math::Vector3d screenEndX = WorldToScreen(endX);
        Math::Vector3d screenEndY = WorldToScreen(endY);
        Math::Vector3d screenEndZ = WorldToScreen(endZ);
        
        ImVec2 screenPos2D(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y));
        ImVec2 screenEndX2D(static_cast<float>(screenEndX.x), static_cast<float>(screenEndX.y));
        ImVec2 screenEndY2D(static_cast<float>(screenEndY.x), static_cast<float>(screenEndY.y));
        ImVec2 screenEndZ2D(static_cast<float>(screenEndZ.x), static_cast<float>(screenEndZ.y));
        
        // Draw X axis (red)
        drawList->AddLine(screenPos2D, screenEndX2D, IM_COL32(255, 0, 0, 255), 2.0f);
        // Draw Y axis (green)
        drawList->AddLine(screenPos2D, screenEndY2D, IM_COL32(0, 255, 0, 255), 2.0f);
        // Draw Z axis (blue)
        drawList->AddLine(screenPos2D, screenEndZ2D, IM_COL32(0, 100, 255, 255), 2.0f);
    }
    
    return changed;
}

bool Handles::RotationHandle(Math::Quaterniond& rotation, const Math::Vector3d& position) {
    ImGuiIO& io = ImGui::GetIO();
    bool changed = false;
    
    // Transform position to handle space
    Math::Vector3d handlePos = currentMatrix_.transformPoint(position);
    Math::Vector3d screenPos = WorldToScreen(handlePos);
    
    if (!IsPointInViewport(screenPos)) {
        return false;
    }
    
    // Get axis directions in world space
    Math::Vector3d axisX = rotation.rotate(Math::Vector3d::right);
    Math::Vector3d axisY = rotation.rotate(Math::Vector3d::up);
    Math::Vector3d axisZ = rotation.rotate(Math::Vector3d::forward);
    
    // Calculate handle size (screen-space size)
    float handleSize = 50.0f; // Pixels
    float radius = handleSize * 0.5f;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 center(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y));
    
    // Draw rotation rings for each axis
    // X axis (red)
    DrawWireArc(position, axisX, axisY, 360.0f, radius);
    // Y axis (green)
    DrawWireArc(position, axisY, axisZ, 360.0f, radius);
    // Z axis (blue)
    DrawWireArc(position, axisZ, axisX, 360.0f, radius);
    
    // Handle mouse interaction
    ImVec2 mousePos = io.MousePos;
    float mouseDist = std::sqrt((mousePos.x - center.x) * (mousePos.x - center.x) + 
                                 (mousePos.y - center.y) * (mousePos.y - center.y));
    
    bool isHovered = std::abs(mouseDist - radius) < 5.0f; // 5 pixel tolerance
    
    if (isHovered && io.MouseDown[0] && !isDragging_) {
        isDragging_ = true;
        activeHandleAxis_ = 0; // Start dragging
        dragStartPos_ = Math::Vector3d(mousePos.x, mousePos.y, 0.0);
        dragStartWorldPos_ = position;
    }
    
    if (isDragging_ && io.MouseDown[0]) {
        Math::Vector3d currentMousePos(mousePos.x, mousePos.y, 0.0);
        Math::Vector3d delta = currentMousePos - dragStartPos_;
        
        // Calculate rotation based on mouse movement
        double angleX = delta.y * 0.01; // Vertical movement rotates around X
        double angleY = delta.x * 0.01; // Horizontal movement rotates around Y
        
        Math::Quaterniond rotX = Math::Quaterniond::angleAxis(angleX, axisX);
        Math::Quaterniond rotY = Math::Quaterniond::angleAxis(angleY, axisY);
        
        rotation = rotY * rotX * rotation;
        rotation.normalize();
        changed = true;
        
        dragStartPos_ = currentMousePos;
    }
    
    if (!io.MouseDown[0]) {
        isDragging_ = false;
        activeHandleAxis_ = -1;
    }
    
    return changed;
}

bool Handles::ScaleHandle(Math::Vector3d& scale, const Math::Vector3d& position, const Math::Quaterniond& rotation) {
    ImGuiIO& io = ImGui::GetIO();
    bool changed = false;
    
    // Transform position to handle space
    Math::Vector3d handlePos = currentMatrix_.transformPoint(position);
    Math::Vector3d screenPos = WorldToScreen(handlePos);
    
    if (!IsPointInViewport(screenPos)) {
        return false;
    }
    
    // Get axis directions in world space
    Math::Vector3d axisX = rotation.rotate(Math::Vector3d::right);
    Math::Vector3d axisY = rotation.rotate(Math::Vector3d::up);
    Math::Vector3d axisZ = rotation.rotate(Math::Vector3d::forward);
    
    // Calculate handle size (screen-space size)
    float handleSize = 50.0f; // Pixels
    float handleLength = handleSize * 0.8f;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return false;
    
    // Draw scale handles for each axis
    Math::Vector3d endX = handlePos + axisX * handleLength;
    Math::Vector3d endY = handlePos + axisY * handleLength;
    Math::Vector3d endZ = handlePos + axisZ * handleLength;
    
    Math::Vector3d screenEndX = WorldToScreen(endX);
    Math::Vector3d screenEndY = WorldToScreen(endY);
    Math::Vector3d screenEndZ = WorldToScreen(endZ);
    
    ImVec2 screenPos2D(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y));
    ImVec2 screenEndX2D(static_cast<float>(screenEndX.x), static_cast<float>(screenEndX.y));
    ImVec2 screenEndY2D(static_cast<float>(screenEndY.x), static_cast<float>(screenEndY.y));
    ImVec2 screenEndZ2D(static_cast<float>(screenEndZ.x), static_cast<float>(screenEndZ.y));
    
    // Draw X axis (red)
    drawList->AddLine(screenPos2D, screenEndX2D, IM_COL32(255, 0, 0, 255), 2.0f);
    drawList->AddCircleFilled(screenEndX2D, 5.0f, IM_COL32(255, 0, 0, 255));
    
    // Draw Y axis (green)
    drawList->AddLine(screenPos2D, screenEndY2D, IM_COL32(0, 255, 0, 255), 2.0f);
    drawList->AddCircleFilled(screenEndY2D, 5.0f, IM_COL32(0, 255, 0, 255));
    
    // Draw Z axis (blue)
    drawList->AddLine(screenPos2D, screenEndZ2D, IM_COL32(0, 100, 255, 255), 2.0f);
    drawList->AddCircleFilled(screenEndZ2D, 5.0f, IM_COL32(0, 100, 255, 255));
    
    // Handle mouse interaction
    ImVec2 mousePos = io.MousePos;
    int hoveredAxis = -1;
    float minDist = 10.0f; // 10 pixel tolerance
    
    // Check which axis is closest to mouse
    float distX = std::sqrt((mousePos.x - screenEndX2D.x) * (mousePos.x - screenEndX2D.x) + 
                            (mousePos.y - screenEndX2D.y) * (mousePos.y - screenEndX2D.y));
    float distY = std::sqrt((mousePos.x - screenEndY2D.x) * (mousePos.x - screenEndY2D.x) + 
                            (mousePos.y - screenEndY2D.y) * (mousePos.y - screenEndY2D.y));
    float distZ = std::sqrt((mousePos.x - screenEndZ2D.x) * (mousePos.x - screenEndZ2D.x) + 
                            (mousePos.y - screenEndZ2D.y) * (mousePos.y - screenEndZ2D.y));
    
    if (distX < minDist) { hoveredAxis = 0; minDist = distX; }
    if (distY < minDist) { hoveredAxis = 1; minDist = distY; }
    if (distZ < minDist) { hoveredAxis = 2; minDist = distZ; }
    
    if (hoveredAxis >= 0 && io.MouseDown[0] && !isDragging_) {
        isDragging_ = true;
        activeHandleAxis_ = hoveredAxis;
        dragStartPos_ = Math::Vector3d(mousePos.x, mousePos.y, 0.0);
        dragStartWorldPos_ = handlePos;
    }
    
    if (isDragging_ && io.MouseDown[0] && activeHandleAxis_ >= 0) {
        Math::Vector3d currentMousePos(mousePos.x, mousePos.y, 0.0);
        Math::Vector3d delta = currentMousePos - dragStartPos_;
        
        // Calculate scale delta based on mouse movement along the axis
        double scaleDelta = delta.magnitude() * 0.01;
        if (delta.magnitude() < 0.0) scaleDelta = -scaleDelta;
        
        // Apply scale to the active axis
        if (activeHandleAxis_ == 0) {
            scale.x += scaleDelta;
            scale.x = std::max(0.01, scale.x); // Prevent negative scale
        } else if (activeHandleAxis_ == 1) {
            scale.y += scaleDelta;
            scale.y = std::max(0.01, scale.y);
        } else if (activeHandleAxis_ == 2) {
            scale.z += scaleDelta;
            scale.z = std::max(0.01, scale.z);
        }
        
        changed = true;
        dragStartPos_ = currentMousePos;
    }
    
    if (!io.MouseDown[0]) {
        isDragging_ = false;
        activeHandleAxis_ = -1;
    }
    
    return changed;
}

bool Handles::FreeMoveHandle(Math::Vector3d& position, const Math::Quaterniond& rotation, float size) {
    ImGuiIO& io = ImGui::GetIO();
    bool changed = false;
    
    // Free move handle - allows movement in any direction
    Math::Vector3d handlePos = currentMatrix_.transformPoint(position);
    Math::Vector3d screenPos = WorldToScreen(handlePos);
    
    if (!IsPointInViewport(screenPos)) {
        return false;
    }
    
    // Draw handle as a circle or sphere
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return false;
    
    ImVec2 center(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y));
    ImU32 color = IM_COL32(
        static_cast<int>(currentColor_.r * 255),
        static_cast<int>(currentColor_.g * 255),
        static_cast<int>(currentColor_.b * 255),
        static_cast<int>(currentColor_.a * 255)
    );
    drawList->AddCircle(center, size, color, 32, 2.0f);
    drawList->AddCircleFilled(center, size * 0.5f, color);
    
    // Handle mouse interaction
    ImVec2 mousePos = io.MousePos;
    float mouseDist = std::sqrt((mousePos.x - center.x) * (mousePos.x - center.x) + 
                                 (mousePos.y - center.y) * (mousePos.y - center.y));
    
    bool isHovered = mouseDist < size;
    
    if (isHovered && io.MouseDown[0] && !isDragging_) {
        isDragging_ = true;
        activeHandleAxis_ = 3; // All axes
        dragStartPos_ = Math::Vector3d(mousePos.x, mousePos.y, 0.0);
        dragStartWorldPos_ = handlePos;
    }
    
    if (isDragging_ && io.MouseDown[0] && activeHandleAxis_ == 3) {
        Math::Vector3d currentMousePos(mousePos.x, mousePos.y, 0.0);
        Math::Vector3d screenDelta = currentMousePos - dragStartPos_;
        
        // Convert screen delta to world space movement
        // Get camera right and up vectors from view matrix
        Math::Matrix4d invView = viewMatrix_.inverse();
        Math::Vector3d cameraRight(invView(0, 0), invView(1, 0), invView(2, 0));
        Math::Vector3d cameraUp(invView(0, 1), invView(1, 1), invView(2, 1));
        cameraRight.normalize();
        cameraUp.normalize();
        
        // Calculate world space movement
        Math::Vector3d worldDelta = cameraRight * screenDelta.x * 0.01 + cameraUp * (-screenDelta.y) * 0.01;
        
        // Apply movement
        position += worldDelta;
        changed = true;
        
        dragStartPos_ = currentMousePos;
        dragStartWorldPos_ = currentMatrix_.transformPoint(position);
    }
    
    if (!io.MouseDown[0]) {
        isDragging_ = false;
        activeHandleAxis_ = -1;
    }
    
    return changed;
}

void Handles::DrawWireArc(const Math::Vector3d& center, const Math::Vector3d& normal,
                         const Math::Vector3d& from, float angle, float radius) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return;
    
    // Calculate arc points
    int segments = static_cast<int>(std::abs(angle) / 5.0f) + 1; // One segment per 5 degrees
    segments = std::min(segments, 64); // Limit segments
    
    std::vector<ImVec2> screenPoints;
    screenPoints.reserve(segments + 1);
    
    Math::Quaterniond rotAxis = Math::Quaterniond::angleAxis(angle / segments, normal.normalized());
    Math::Vector3d currentDir = from.normalized() * radius;
    
    for (int i = 0; i <= segments; ++i) {
        Math::Vector3d worldPos = center + currentDir;
        Math::Vector3d screenPos = WorldToScreen(worldPos);
        screenPoints.push_back(ImVec2(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y)));
        
        if (i < segments) {
            currentDir = rotAxis.rotate(currentDir);
        }
    }
    
    // Draw polyline
    ImU32 color = IM_COL32(
        static_cast<int>(currentColor_.r * 255),
        static_cast<int>(currentColor_.g * 255),
        static_cast<int>(currentColor_.b * 255),
        static_cast<int>(currentColor_.a * 255)
    );
    
    for (size_t i = 0; i < screenPoints.size() - 1; ++i) {
        drawList->AddLine(screenPoints[i], screenPoints[i + 1], color, 1.0f);
    }
}

void Handles::DrawSolidArc(const Math::Vector3d& center, const Math::Vector3d& normal,
                          const Math::Vector3d& from, float angle, float radius) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return;
    
    // Calculate arc points
    int segments = static_cast<int>(std::abs(angle) / 5.0f) + 1;
    segments = std::min(segments, 64);
    
    std::vector<ImVec2> screenPoints;
    screenPoints.reserve(segments + 2);
    
    // Add center point
    Math::Vector3d screenCenter = WorldToScreen(center);
    screenPoints.push_back(ImVec2(static_cast<float>(screenCenter.x), static_cast<float>(screenCenter.y)));
    
    Math::Quaterniond rotAxis = Math::Quaterniond::angleAxis(angle / segments, normal.normalized());
    Math::Vector3d currentDir = from.normalized() * radius;
    
    for (int i = 0; i <= segments; ++i) {
        Math::Vector3d worldPos = center + currentDir;
        Math::Vector3d screenPos = WorldToScreen(worldPos);
        screenPoints.push_back(ImVec2(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y)));
        
        if (i < segments) {
            currentDir = rotAxis.rotate(currentDir);
        }
    }
    
    // Draw filled polygon
    ImU32 color = IM_COL32(
        static_cast<int>(currentColor_.r * 255),
        static_cast<int>(currentColor_.g * 255),
        static_cast<int>(currentColor_.b * 255),
        static_cast<int>(currentColor_.a * 128) // Semi-transparent for solid
    );
    
    if (screenPoints.size() >= 3) {
        drawList->AddConvexPolyFilled(screenPoints.data(), static_cast<int>(screenPoints.size()), color);
    }
}

void Handles::Label(const Math::Vector3d& position, const std::string& text) {
    Math::Vector3d screenPos = WorldToScreen(position);
    
    if (IsPointInViewport(screenPos)) {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        if (drawList) {
            ImVec2 pos(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y));
            ImU32 color = IM_COL32(
                static_cast<int>(currentColor_.r * 255),
                static_cast<int>(currentColor_.g * 255),
                static_cast<int>(currentColor_.b * 255),
                static_cast<int>(currentColor_.a * 255)
            );
            drawList->AddText(pos, color, text.c_str());
        }
    }
}

void Handles::DrawBezier(const Math::Vector3d& startPosition, const Math::Vector3d& endPosition,
                        const Math::Vector3d& startTangent, const Math::Vector3d& endTangent) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return;
    
    // Calculate Bezier curve points
    int segments = 32;
    std::vector<ImVec2> screenPoints;
    screenPoints.reserve(segments + 1);
    
    for (int i = 0; i <= segments; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(segments);
        float t2 = t * t;
        float t3 = t2 * t;
        float mt = 1.0f - t;
        float mt2 = mt * mt;
        float mt3 = mt2 * mt;
        
        // Bezier curve formula: B(t) = (1-t)^3*P0 + 3*(1-t)^2*t*P1 + 3*(1-t)*t^2*P2 + t^3*P3
        Math::Vector3d point = startPosition * mt3 +
                               (startPosition + startTangent) * (3.0 * mt2 * t) +
                               (endPosition - endTangent) * (3.0 * mt * t2) +
                               endPosition * t3;
        
        Math::Vector3d screenPos = WorldToScreen(point);
        screenPoints.push_back(ImVec2(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y)));
    }
    
    // Draw polyline
    ImU32 color = IM_COL32(
        static_cast<int>(currentColor_.r * 255),
        static_cast<int>(currentColor_.g * 255),
        static_cast<int>(currentColor_.b * 255),
        static_cast<int>(currentColor_.a * 255)
    );
    
    for (size_t i = 0; i < screenPoints.size() - 1; ++i) {
        drawList->AddLine(screenPoints[i], screenPoints[i + 1], color, 2.0f);
    }
}

void Handles::DrawPolyLine(const std::vector<Math::Vector3d>& points) {
    if (points.size() < 2) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return;
    
    ImU32 color = IM_COL32(
        static_cast<int>(currentColor_.r * 255),
        static_cast<int>(currentColor_.g * 255),
        static_cast<int>(currentColor_.b * 255),
        static_cast<int>(currentColor_.a * 255)
    );
    
    for (size_t i = 0; i < points.size() - 1; ++i) {
        Math::Vector3d screenPos1 = WorldToScreen(points[i]);
        Math::Vector3d screenPos2 = WorldToScreen(points[i + 1]);
        
        if (IsPointInViewport(screenPos1) || IsPointInViewport(screenPos2)) {
            drawList->AddLine(
                ImVec2(static_cast<float>(screenPos1.x), static_cast<float>(screenPos1.y)),
                ImVec2(static_cast<float>(screenPos2.x), static_cast<float>(screenPos2.y)),
                color, 1.0f
            );
        }
    }
}

void Handles::DrawAAPolyLine(const std::vector<Math::Vector3d>& points) {
    // Anti-aliased polyline (uses thicker line with alpha)
    if (points.size() < 2) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return;
    
    ImU32 color = IM_COL32(
        static_cast<int>(currentColor_.r * 255),
        static_cast<int>(currentColor_.g * 255),
        static_cast<int>(currentColor_.b * 255),
        static_cast<int>(currentColor_.a * 255)
    );
    
    // Convert to ImVec2 array
    std::vector<ImVec2> screenPoints;
    screenPoints.reserve(points.size());
    
    for (const auto& point : points) {
        Math::Vector3d screenPos = WorldToScreen(point);
        screenPoints.push_back(ImVec2(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y)));
    }
    
    // Draw anti-aliased polyline (thicker line)
    drawList->AddPolyline(screenPoints.data(), static_cast<int>(screenPoints.size()), color, 
                         ImDrawFlags_None, 2.0f);
}

void Handles::SetMatrix(const Math::Matrix4d& matrix) {
    currentMatrix_ = matrix;
}

Math::Matrix4d Handles::GetMatrix() {
    return currentMatrix_;
}

void Handles::PushMatrix() {
    matrixStack_.push_back(currentMatrix_);
}

void Handles::PopMatrix() {
    if (!matrixStack_.empty()) {
        currentMatrix_ = matrixStack_.back();
        matrixStack_.pop_back();
    }
}

void Handles::SetViewProjectionMatrix(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix) {
    viewMatrix_ = viewMatrix;
    projMatrix_ = projMatrix;
}

void Handles::SetViewport(int x, int y, int width, int height) {
    viewportX_ = x;
    viewportY_ = y;
    viewportWidth_ = width;
    viewportHeight_ = height;
}

Math::Vector3d Handles::WorldToScreen(const Math::Vector3d& worldPos) {
    // Transform world position to screen coordinates
    Math::Matrix4d viewProj = projMatrix_ * viewMatrix_;
    Math::Vector4d clipPos = viewProj * Math::Vector4d(worldPos.x, worldPos.y, worldPos.z, 1.0);
    
    // Perspective divide
    if (std::abs(clipPos.w) > 1e-6) {
        clipPos.x /= clipPos.w;
        clipPos.y /= clipPos.w;
        clipPos.z /= clipPos.w;
    }
    
    // Convert to screen coordinates
    double screenX = (clipPos.x * 0.5 + 0.5) * viewportWidth_ + viewportX_;
    double screenY = (1.0 - (clipPos.y * 0.5 + 0.5)) * viewportHeight_ + viewportY_;
    
    return Math::Vector3d(screenX, screenY, clipPos.z);
}

Math::Vector3d Handles::ScreenToWorld(const Math::Vector3d& screenPos, double depth) {
    // Convert screen coordinates to world coordinates
    // This is a simplified implementation
    Math::Matrix4d invViewProj = (projMatrix_ * viewMatrix_).inverse();
    
    // Normalize screen coordinates
    double nx = (screenPos.x - viewportX_) / viewportWidth_ * 2.0 - 1.0;
    double ny = 1.0 - (screenPos.y - viewportY_) / viewportHeight_ * 2.0;
    
    Math::Vector4d clipPos(nx, ny, depth, 1.0);
    Math::Vector4d worldPos = invViewProj * clipPos;
    
    if (std::abs(worldPos.w) > 1e-6) {
        worldPos.x /= worldPos.w;
        worldPos.y /= worldPos.w;
        worldPos.z /= worldPos.w;
    }
    
    return Math::Vector3d(worldPos.x, worldPos.y, worldPos.z);
}

bool Handles::IsPointInViewport(const Math::Vector3d& screenPos) {
    return screenPos.x >= viewportX_ && screenPos.x <= viewportX_ + viewportWidth_ &&
           screenPos.y >= viewportY_ && screenPos.y <= viewportY_ + viewportHeight_;
}

bool Handles::HandleAxisInteraction(const Math::Vector3d& position, const Math::Vector3d& axis,
                                    double& value, float handleSize) {
    // Simplified axis interaction
    // In a full implementation, this would handle mouse dragging along the axis
    return false;
}

bool Handles::HandlePlaneInteraction(const Math::Vector3d& position, const Math::Vector3d& normal,
                                     Math::Vector3d& offset) {
    // Simplified plane interaction
    // In a full implementation, this would handle mouse dragging on a plane
    return false;
}

bool Handles::IsMouseOverHandle(const Math::Vector3d& screenPos, float handleSize) {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mousePos = io.MousePos;
    float dist = std::sqrt((mousePos.x - static_cast<float>(screenPos.x)) * (mousePos.x - static_cast<float>(screenPos.x)) +
                           (mousePos.y - static_cast<float>(screenPos.y)) * (mousePos.y - static_cast<float>(screenPos.y)));
    return dist < handleSize;
}

Math::Vector3d Handles::GetMouseDeltaWorld(const Math::Vector3d& axis) {
    ImGuiIO& io = ImGui::GetIO();
    if (!isDragging_) {
        return Math::Vector3d::zero;
    }
    
    ImVec2 mousePos = io.MousePos;
    Math::Vector3d currentMousePos(mousePos.x, mousePos.y, 0.0);
    Math::Vector3d screenDelta = currentMousePos - dragStartPos_;
    
    // Project screen delta onto world axis
    // This is simplified - a full implementation would properly project to the axis
    return axis * screenDelta.magnitude() * 0.01;
}

bool Handles::RectHandle(Math::Rect& rect, const Math::Vector3d& position, const Math::Quaterniond& rotation) {
    ImGuiIO& io = ImGui::GetIO();
    bool changed = false;
    
    // Transform position to handle space
    Math::Vector3d handlePos = currentMatrix_.transformPoint(position);
    Math::Vector3d screenPos = WorldToScreen(handlePos);
    
    if (!IsPointInViewport(screenPos)) {
        return false;
    }
    
    // Calculate rect corners in screen space
    Math::Vector2d rectSize = rect.GetSize();
    Math::Vector2d rectMin = rect.GetMin();
    Math::Vector2d rectMax = rect.GetMax();
    
    // Convert rect corners to world space (simplified - assumes rect is in XY plane)
    Math::Vector3d worldMin(rectMin.x, rectMin.y, position.z);
    Math::Vector3d worldMax(rectMax.x, rectMax.y, position.z);
    
    Math::Vector3d screenMin = WorldToScreen(worldMin);
    Math::Vector3d screenMax = WorldToScreen(worldMax);
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return false;
    
    // Draw rect outline
    ImVec2 min2D(static_cast<float>(screenMin.x), static_cast<float>(screenMin.y));
    ImVec2 max2D(static_cast<float>(screenMax.x), static_cast<float>(screenMax.y));
    
    ImU32 color = IM_COL32(
        static_cast<int>(currentColor_.r * 255),
        static_cast<int>(currentColor_.g * 255),
        static_cast<int>(currentColor_.b * 255),
        static_cast<int>(currentColor_.a * 255)
    );
    
    drawList->AddRect(min2D, max2D, color, 0.0f, 0, 2.0f);
    
    // Draw corner handles
    float handleSize = 8.0f;
    std::vector<ImVec2> corners = {
        min2D,
        ImVec2(max2D.x, min2D.y),
        max2D,
        ImVec2(min2D.x, max2D.y)
    };
    
    for (const auto& corner : corners) {
        drawList->AddCircleFilled(corner, handleSize, color);
    }
    
    // Handle mouse interaction
    ImVec2 mousePos = io.MousePos;
    int hoveredCorner = -1;
    float minDist = handleSize * 2.0f;
    
    // Check which corner is closest
    for (size_t i = 0; i < corners.size(); ++i) {
        float dist = std::sqrt((mousePos.x - corners[i].x) * (mousePos.x - corners[i].x) +
                               (mousePos.y - corners[i].y) * (mousePos.y - corners[i].y));
        if (dist < minDist) {
            minDist = dist;
            hoveredCorner = static_cast<int>(i);
        }
    }
    
    if (hoveredCorner >= 0 && io.MouseDown[0] && !isDragging_) {
        isDragging_ = true;
        activeHandleAxis_ = hoveredCorner;
        dragStartPos_ = Math::Vector3d(mousePos.x, mousePos.y, 0.0);
        dragStartWorldPos_ = handlePos;
    }
    
    if (isDragging_ && io.MouseDown[0] && activeHandleAxis_ >= 0) {
        Math::Vector3d currentMousePos(mousePos.x, mousePos.y, 0.0);
        Math::Vector3d screenDelta = currentMousePos - dragStartPos_;
        
        // Convert screen delta to rect space (simplified)
        double deltaX = screenDelta.x * 0.01;
        double deltaY = -screenDelta.y * 0.01; // Flip Y
        
        // Adjust rect based on dragged corner
        if (activeHandleAxis_ == 0) { // Bottom-left
            rect.x += deltaX;
            rect.y += deltaY;
            rect.width -= deltaX;
            rect.height -= deltaY;
        } else if (activeHandleAxis_ == 1) { // Bottom-right
            rect.y += deltaY;
            rect.width += deltaX;
            rect.height -= deltaY;
        } else if (activeHandleAxis_ == 2) { // Top-right
            rect.width += deltaX;
            rect.height += deltaY;
        } else if (activeHandleAxis_ == 3) { // Top-left
            rect.x += deltaX;
            rect.width -= deltaX;
            rect.height += deltaY;
        }
        
        // Clamp to minimum size
        if (rect.width < 0.01) rect.width = 0.01;
        if (rect.height < 0.01) rect.height = 0.01;
        
        changed = true;
        dragStartPos_ = currentMousePos;
    }
    
    if (!io.MouseDown[0]) {
        isDragging_ = false;
        activeHandleAxis_ = -1;
    }
    
    return changed;
}

} // namespace UI
} // namespace Engine
