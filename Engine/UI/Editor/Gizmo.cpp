#include "Gizmo.h"
#include "EditorAPI.h"
#include "UndoCommands.h"
#include "UndoSystem.h"
#include "../../Systems/Input/Input.h"
#include "../../Systems/Input/InputManager.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <cmath>
#include <algorithm>

namespace Engine {
namespace UI {

Gizmo::Gizmo() {
}

bool Gizmo::Render(EntityID targetId, Operation operation, Mode mode,
                   const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix,
                   int viewportWidth, int viewportHeight) {
    if (targetId == 0) {
        return false;
    }
    
    operation_ = operation;
    mode_ = mode;
    targetId_ = targetId;
    viewportWidth_ = viewportWidth;
    viewportHeight_ = viewportHeight;
    
    // Get transform info
    auto transformInfo = EditorAPI::GetTransformInfo(targetId);
    gizmoPosition_.x = transformInfo.position[0];
    gizmoPosition_.y = transformInfo.position[1];
    gizmoPosition_.z = transformInfo.position[2];
    
    // Get rotation from quaternion
    Math::Quaterniond quat(
        transformInfo.rotation[0],
        transformInfo.rotation[1],
        transformInfo.rotation[2],
        transformInfo.rotation[3]
    );
    gizmoRotation_ = quat;
    
    gizmoScale_.x = transformInfo.scale[0];
    gizmoScale_.y = transformInfo.scale[1];
    gizmoScale_.z = transformInfo.scale[2];
    
    // Reset undo state when target changes
    if (targetId_ != targetId) {
        hasUndoState_ = false;
    }
    
    // Render gizmo based on operation
    bool handled = false;
    switch (operation_) {
        case Operation::Translate:
            RenderTranslateGizmo(viewMatrix, projMatrix);
            handled = HandleTranslateInteraction(viewMatrix, projMatrix);
            break;
        case Operation::Rotate:
            RenderRotateGizmo(viewMatrix, projMatrix);
            handled = HandleRotateInteraction(viewMatrix, projMatrix);
            break;
        case Operation::Scale:
            RenderScaleGizmo(viewMatrix, projMatrix);
            handled = HandleScaleInteraction(viewMatrix, projMatrix);
            break;
        default:
            break;
    }
    
    isUsing_ = handled;
    return handled;
}

void Gizmo::RenderTranslateGizmo(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return;
    
    Math::Matrix4d viewProj = projMatrix * viewMatrix;
    
    // Gizmo size in world units
    double gizmoSize = 1.0;
    
    // Get axis directions
    Math::Vector3d axisX = GetAxisDirection(0);
    Math::Vector3d axisY = GetAxisDirection(1);
    Math::Vector3d axisZ = GetAxisDirection(2);
    
    // Colors for each axis (Unity style: Red=X, Green=Y, Blue=Z)
    ImU32 colorX = IM_COL32(255, 0, 0, 255);
    ImU32 colorY = IM_COL32(0, 255, 0, 255);
    ImU32 colorZ = IM_COL32(0, 100, 255, 255);
    
    // Draw X axis arrow
    Math::Vector3d startX = gizmoPosition_;
    Math::Vector3d endX = gizmoPosition_ + axisX * gizmoSize;
    Math::Vector3d screenStartX = WorldToScreen(startX, viewProj);
    Math::Vector3d screenEndX = WorldToScreen(endX, viewProj);
    
    drawList->AddLine(
        ImVec2(static_cast<float>(screenStartX.x), static_cast<float>(screenStartX.y)),
        ImVec2(static_cast<float>(screenEndX.x), static_cast<float>(screenEndX.y)),
        colorX, 3.0f
    );
    
    // Draw arrow head for X axis (simplified triangle)
    Math::Vector3d arrowHeadX = endX - axisX * 0.1;
    Math::Vector3d screenHeadX = WorldToScreen(arrowHeadX, viewProj);
    drawList->AddCircleFilled(
        ImVec2(static_cast<float>(screenEndX.x), static_cast<float>(screenEndX.y)),
        5.0f, colorX
    );
    
    // Draw Y axis arrow
    Math::Vector3d startY = gizmoPosition_;
    Math::Vector3d endY = gizmoPosition_ + axisY * gizmoSize;
    Math::Vector3d screenStartY = WorldToScreen(startY, viewProj);
    Math::Vector3d screenEndY = WorldToScreen(endY, viewProj);
    
    drawList->AddLine(
        ImVec2(static_cast<float>(screenStartY.x), static_cast<float>(screenStartY.y)),
        ImVec2(static_cast<float>(screenEndY.x), static_cast<float>(screenEndY.y)),
        colorY, 3.0f
    );
    
    drawList->AddCircleFilled(
        ImVec2(static_cast<float>(screenEndY.x), static_cast<float>(screenEndY.y)),
        5.0f, colorY
    );
    
    // Draw Z axis arrow
    Math::Vector3d startZ = gizmoPosition_;
    Math::Vector3d endZ = gizmoPosition_ + axisZ * gizmoSize;
    Math::Vector3d screenStartZ = WorldToScreen(startZ, viewProj);
    Math::Vector3d screenEndZ = WorldToScreen(endZ, viewProj);
    
    drawList->AddLine(
        ImVec2(static_cast<float>(screenStartZ.x), static_cast<float>(screenStartZ.y)),
        ImVec2(static_cast<float>(screenEndZ.x), static_cast<float>(screenEndZ.y)),
        colorZ, 3.0f
    );
    
    drawList->AddCircleFilled(
        ImVec2(static_cast<float>(screenEndZ.x), static_cast<float>(screenEndZ.y)),
        5.0f, colorZ
    );
    
    // Draw center sphere
    Math::Vector3d screenCenter = WorldToScreen(gizmoPosition_, viewProj);
    drawList->AddCircleFilled(
        ImVec2(static_cast<float>(screenCenter.x), static_cast<float>(screenCenter.y)),
        4.0f, IM_COL32(255, 255, 255, 255)
    );
}

void Gizmo::RenderRotateGizmo(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return;
    
    Math::Matrix4d viewProj = projMatrix * viewMatrix;
    
    // Gizmo radius in world units
    double gizmoRadius = 1.0;
    int segments = 64;
    
    // Get axis directions
    Math::Vector3d axisX = GetAxisDirection(0);
    Math::Vector3d axisY = GetAxisDirection(1);
    Math::Vector3d axisZ = GetAxisDirection(2);
    
    // Colors for each axis
    ImU32 colorX = IM_COL32(255, 0, 0, 255);
    ImU32 colorY = IM_COL32(0, 255, 0, 255);
    ImU32 colorZ = IM_COL32(0, 100, 255, 255);
    
    // Draw rotation circles for each axis
    // X axis circle (YZ plane)
    for (int i = 0; i < segments; ++i) {
        double angle1 = (i * 2.0 * 3.14159) / segments;
        double angle2 = ((i + 1) * 2.0 * 3.14159) / segments;
        
        Math::Vector3d point1 = gizmoPosition_ + (axisY * std::cos(angle1) + axisZ * std::sin(angle1)) * gizmoRadius;
        Math::Vector3d point2 = gizmoPosition_ + (axisY * std::cos(angle2) + axisZ * std::sin(angle2)) * gizmoRadius;
        
        Math::Vector3d screen1 = WorldToScreen(point1, viewProj);
        Math::Vector3d screen2 = WorldToScreen(point2, viewProj);
        
        drawList->AddLine(
            ImVec2(static_cast<float>(screen1.x), static_cast<float>(screen1.y)),
            ImVec2(static_cast<float>(screen2.x), static_cast<float>(screen2.y)),
            colorX, 2.0f
        );
    }
    
    // Y axis circle (XZ plane)
    for (int i = 0; i < segments; ++i) {
        double angle1 = (i * 2.0 * 3.14159) / segments;
        double angle2 = ((i + 1) * 2.0 * 3.14159) / segments;
        
        Math::Vector3d point1 = gizmoPosition_ + (axisX * std::cos(angle1) + axisZ * std::sin(angle1)) * gizmoRadius;
        Math::Vector3d point2 = gizmoPosition_ + (axisX * std::cos(angle2) + axisZ * std::sin(angle2)) * gizmoRadius;
        
        Math::Vector3d screen1 = WorldToScreen(point1, viewProj);
        Math::Vector3d screen2 = WorldToScreen(point2, viewProj);
        
        drawList->AddLine(
            ImVec2(static_cast<float>(screen1.x), static_cast<float>(screen1.y)),
            ImVec2(static_cast<float>(screen2.x), static_cast<float>(screen2.y)),
            colorY, 2.0f
        );
    }
    
    // Z axis circle (XY plane)
    for (int i = 0; i < segments; ++i) {
        double angle1 = (i * 2.0 * 3.14159) / segments;
        double angle2 = ((i + 1) * 2.0 * 3.14159) / segments;
        
        Math::Vector3d point1 = gizmoPosition_ + (axisX * std::cos(angle1) + axisY * std::sin(angle1)) * gizmoRadius;
        Math::Vector3d point2 = gizmoPosition_ + (axisX * std::cos(angle2) + axisY * std::sin(angle2)) * gizmoRadius;
        
        Math::Vector3d screen1 = WorldToScreen(point1, viewProj);
        Math::Vector3d screen2 = WorldToScreen(point2, viewProj);
        
        drawList->AddLine(
            ImVec2(static_cast<float>(screen1.x), static_cast<float>(screen1.y)),
            ImVec2(static_cast<float>(screen2.x), static_cast<float>(screen2.y)),
            colorZ, 2.0f
        );
    }
    
    // Draw center sphere
    Math::Vector3d screenCenter = WorldToScreen(gizmoPosition_, viewProj);
    drawList->AddCircleFilled(
        ImVec2(static_cast<float>(screenCenter.x), static_cast<float>(screenCenter.y)),
        4.0f, IM_COL32(255, 255, 255, 255)
    );
}

void Gizmo::RenderScaleGizmo(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList) return;
    
    Math::Matrix4d viewProj = projMatrix * viewMatrix;
    
    // Gizmo size in world units
    double gizmoSize = 1.0;
    double cubeSize = 0.1; // Size of the scale cubes
    
    // Get axis directions
    Math::Vector3d axisX = GetAxisDirection(0);
    Math::Vector3d axisY = GetAxisDirection(1);
    Math::Vector3d axisZ = GetAxisDirection(2);
    
    // Colors for each axis
    ImU32 colorX = IM_COL32(255, 0, 0, 255);
    ImU32 colorY = IM_COL32(0, 255, 0, 255);
    ImU32 colorZ = IM_COL32(0, 100, 255, 255);
    
    // Draw X axis line with cube at end
    Math::Vector3d startX = gizmoPosition_;
    Math::Vector3d endX = gizmoPosition_ + axisX * gizmoSize;
    Math::Vector3d screenStartX = WorldToScreen(startX, viewProj);
    Math::Vector3d screenEndX = WorldToScreen(endX, viewProj);
    
    drawList->AddLine(
        ImVec2(static_cast<float>(screenStartX.x), static_cast<float>(screenStartX.y)),
        ImVec2(static_cast<float>(screenEndX.x), static_cast<float>(screenEndX.y)),
        colorX, 3.0f
    );
    
    // Draw cube at end of X axis (simplified as filled circle)
    drawList->AddRectFilled(
        ImVec2(static_cast<float>(screenEndX.x - 5), static_cast<float>(screenEndX.y - 5)),
        ImVec2(static_cast<float>(screenEndX.x + 5), static_cast<float>(screenEndX.y + 5)),
        colorX
    );
    
    // Draw Y axis line with cube at end
    Math::Vector3d startY = gizmoPosition_;
    Math::Vector3d endY = gizmoPosition_ + axisY * gizmoSize;
    Math::Vector3d screenStartY = WorldToScreen(startY, viewProj);
    Math::Vector3d screenEndY = WorldToScreen(endY, viewProj);
    
    drawList->AddLine(
        ImVec2(static_cast<float>(screenStartY.x), static_cast<float>(screenStartY.y)),
        ImVec2(static_cast<float>(screenEndY.x), static_cast<float>(screenEndY.y)),
        colorY, 3.0f
    );
    
    drawList->AddRectFilled(
        ImVec2(static_cast<float>(screenEndY.x - 5), static_cast<float>(screenEndY.y - 5)),
        ImVec2(static_cast<float>(screenEndY.x + 5), static_cast<float>(screenEndY.y + 5)),
        colorY
    );
    
    // Draw Z axis line with cube at end
    Math::Vector3d startZ = gizmoPosition_;
    Math::Vector3d endZ = gizmoPosition_ + axisZ * gizmoSize;
    Math::Vector3d screenStartZ = WorldToScreen(startZ, viewProj);
    Math::Vector3d screenEndZ = WorldToScreen(endZ, viewProj);
    
    drawList->AddLine(
        ImVec2(static_cast<float>(screenStartZ.x), static_cast<float>(screenStartZ.y)),
        ImVec2(static_cast<float>(screenEndZ.x), static_cast<float>(screenEndZ.y)),
        colorZ, 3.0f
    );
    
    drawList->AddRectFilled(
        ImVec2(static_cast<float>(screenEndZ.x - 5), static_cast<float>(screenEndZ.y - 5)),
        ImVec2(static_cast<float>(screenEndZ.x + 5), static_cast<float>(screenEndZ.y + 5)),
        colorZ
    );
    
    // Draw center cube
    Math::Vector3d screenCenter = WorldToScreen(gizmoPosition_, viewProj);
    drawList->AddRectFilled(
        ImVec2(static_cast<float>(screenCenter.x - 4), static_cast<float>(screenCenter.y - 4)),
        ImVec2(static_cast<float>(screenCenter.x + 4), static_cast<float>(screenCenter.y + 4)),
        IM_COL32(255, 255, 255, 255)
    );
}

bool Gizmo::HandleTranslateInteraction(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix) {
    ImGuiIO& io = ImGui::GetIO();
    Math::Matrix4d viewProj = projMatrix * viewMatrix;
    
    // Check if mouse is over viewport
    ImVec2 mousePos = io.MousePos;
    
    // Get viewport offset from ImGui
    ImVec2 viewportPos = ImGui::GetWindowPos();
    ImVec2 viewportSize = ImGui::GetContentRegionAvail();
    
    // Adjust mouse position relative to viewport
    ImVec2 adjustedMousePos(mousePos.x - viewportPos.x, mousePos.y - viewportPos.y);
    
    // Check for mouse down to start drag
    if (Input::GetMouseButtonDown(0)) {
        // Check if mouse is near any axis
        double gizmoSize = 1.0;
        double pickRadius = 0.2; // World units
        
        Math::Vector3d axisX = GetAxisDirection(0);
        Math::Vector3d axisY = GetAxisDirection(1);
        Math::Vector3d axisZ = GetAxisDirection(2);
        
        // Convert mouse to world position using adjusted coordinates
        Math::Vector3d mouseWorldPos = ScreenToWorld(Math::Vector3d(adjustedMousePos.x, adjustedMousePos.y, 0.0), viewProj);
        
        // Check distance to each axis line
        double distToX = DistanceToLine(mouseWorldPos, gizmoPosition_, gizmoPosition_ + axisX * gizmoSize);
        double distToY = DistanceToLine(mouseWorldPos, gizmoPosition_, gizmoPosition_ + axisY * gizmoSize);
        double distToZ = DistanceToLine(mouseWorldPos, gizmoPosition_, gizmoPosition_ + axisZ * gizmoSize);
        
        // Save initial transform state for undo before starting drag
        if (targetId_ != 0 && !hasUndoState_) {
            auto transformInfo = EditorAPI::GetTransformInfo(targetId_);
            dragStartTransformPos_ = Math::Vector3d(transformInfo.position[0], transformInfo.position[1], transformInfo.position[2]);
            dragStartTransformRot_ = Math::Quaterniond(transformInfo.rotation[0], transformInfo.rotation[1], 
                                                       transformInfo.rotation[2], transformInfo.rotation[3]);
            dragStartTransformScale_ = Math::Vector3d(transformInfo.scale[0], transformInfo.scale[1], transformInfo.scale[2]);
            hasUndoState_ = true;
        }
        
        if (distToX < pickRadius) {
            selectedAxis_ = 0;
            isDragging_ = true;
            dragStartPos_ = gizmoPosition_;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        } else if (distToY < pickRadius) {
            selectedAxis_ = 1;
            isDragging_ = true;
            dragStartPos_ = gizmoPosition_;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        } else if (distToZ < pickRadius) {
            selectedAxis_ = 2;
            isDragging_ = true;
            dragStartPos_ = gizmoPosition_;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        }
    }
    
    // Handle dragging
    if (isDragging_ && Input::GetMouseButton(0)) {
        Math::Vector3d currentMouseWorldPos = ScreenToWorld(Math::Vector3d(mousePos.x, mousePos.y, 0.0), viewProj);
        
        // Calculate delta along selected axis
        Math::Vector3d axisDir = GetAxisDirection(selectedAxis_);
        Math::Vector3d delta = currentMouseWorldPos - lastMouseWorldPos_;
        double deltaAlongAxis = Math::Vector3d::dot(delta, axisDir);
        
        // Update position
        gizmoPosition_ = dragStartPos_ + axisDir * deltaAlongAxis;
        
        // Update transform via EditorAPI
        if (targetId_ != 0) {
            EditorAPI::SetTransformPosition(targetId_, gizmoPosition_.x, gizmoPosition_.y, gizmoPosition_.z);
        }
        
        lastMouseWorldPos_ = currentMouseWorldPos;
        return true;
    }
    
    // End drag
    if (isDragging_ && Input::GetMouseButtonUp(0)) {
        // Create undo command for translate changes
        if (targetId_ != 0 && hasUndoState_) {
            auto transformInfo = EditorAPI::GetTransformInfo(targetId_);
            Math::Vector3d newPos(transformInfo.position[0], transformInfo.position[1], transformInfo.position[2]);
            Math::Quaterniond newRot(transformInfo.rotation[0], transformInfo.rotation[1], 
                                     transformInfo.rotation[2], transformInfo.rotation[3]);
            Math::Vector3d newScale(transformInfo.scale[0], transformInfo.scale[1], transformInfo.scale[2]);
            
            // Only create undo command if position actually changed
            if (Math::Vector3d::distance(newPos, dragStartTransformPos_) > 1e-6) {
                auto command = std::make_unique<TransformUndoCommand>(
                    targetId_,
                    dragStartTransformPos_, dragStartTransformRot_, dragStartTransformScale_,
                    newPos, newRot, newScale
                );
                UndoSystem::GetInstance().ExecuteCommand(std::move(command));
            }
            hasUndoState_ = false;
        }
        
        isDragging_ = false;
        selectedAxis_ = -1;
        return false;
    }
    
    return isDragging_;
}

double Gizmo::DistanceToLine(const Math::Vector3d& point, const Math::Vector3d& lineStart, const Math::Vector3d& lineEnd) const {
    Math::Vector3d lineDir = (lineEnd - lineStart).normalized();
    Math::Vector3d toPoint = point - lineStart;
    double projection = Math::Vector3d::dot(toPoint, lineDir);
    Math::Vector3d closestPoint = lineStart + lineDir * projection;
    return Math::Vector3d::distance(point, closestPoint);
}

bool Gizmo::HandleRotateInteraction(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix) {
    ImGuiIO& io = ImGui::GetIO();
    Math::Matrix4d viewProj = projMatrix * viewMatrix;
    
    ImVec2 mousePos = io.MousePos;
    ImVec2 viewportPos = ImGui::GetWindowPos();
    ImVec2 adjustedMousePos(mousePos.x - viewportPos.x, mousePos.y - viewportPos.y);
    
    // Check for mouse down to start drag
    if (Input::GetMouseButtonDown(0)) {
        // Check if mouse is near any rotation circle
        double gizmoRadius = 1.0;
        double pickRadius = 0.15; // World units
        
        Math::Vector3d mouseWorldPos = ScreenToWorld(Math::Vector3d(adjustedMousePos.x, adjustedMousePos.y, 0.0), viewProj);
        Math::Vector3d toMouse = (mouseWorldPos - gizmoPosition_).normalized();
        
        // Check distance to each rotation circle plane
        Math::Vector3d axisX = GetAxisDirection(0);
        Math::Vector3d axisY = GetAxisDirection(1);
        Math::Vector3d axisZ = GetAxisDirection(2);
        
        // Project mouse position onto each circle plane and check distance
        double distToXCircle = std::abs(Math::Vector3d::dot(toMouse, axisX));
        double distToYCircle = std::abs(Math::Vector3d::dot(toMouse, axisY));
        double distToZCircle = std::abs(Math::Vector3d::dot(toMouse, axisZ));
        
        double mouseDist = Math::Vector3d::distance(mouseWorldPos, gizmoPosition_);
        
        bool nearAnyCircle = (distToXCircle < pickRadius && std::abs(mouseDist - gizmoRadius) < pickRadius) ||
                             (distToYCircle < pickRadius && std::abs(mouseDist - gizmoRadius) < pickRadius) ||
                             (distToZCircle < pickRadius && std::abs(mouseDist - gizmoRadius) < pickRadius);
        
        if (nearAnyCircle) {
            // Save initial transform state for undo
            if (targetId_ != 0 && !hasUndoState_) {
                auto transformInfo = EditorAPI::GetTransformInfo(targetId_);
                dragStartTransformPos_ = Math::Vector3d(transformInfo.position[0], transformInfo.position[1], transformInfo.position[2]);
                dragStartTransformRot_ = Math::Quaterniond(transformInfo.rotation[0], transformInfo.rotation[1], 
                                                           transformInfo.rotation[2], transformInfo.rotation[3]);
                dragStartTransformScale_ = Math::Vector3d(transformInfo.scale[0], transformInfo.scale[1], transformInfo.scale[2]);
                hasUndoState_ = true;
            }
        }
        
        if (distToXCircle < pickRadius && std::abs(mouseDist - gizmoRadius) < pickRadius) {
            selectedAxis_ = 0;
            isDragging_ = true;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        } else if (distToYCircle < pickRadius && std::abs(mouseDist - gizmoRadius) < pickRadius) {
            selectedAxis_ = 1;
            isDragging_ = true;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        } else if (distToZCircle < pickRadius && std::abs(mouseDist - gizmoRadius) < pickRadius) {
            selectedAxis_ = 2;
            isDragging_ = true;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        }
    }
    
    // Handle dragging
    if (isDragging_ && Input::GetMouseButton(0)) {
        Math::Vector3d currentMouseWorldPos = ScreenToWorld(Math::Vector3d(mousePos.x, mousePos.y, 0.0), viewProj);
        
        // Calculate rotation angle around selected axis
        Math::Vector3d axisDir = GetAxisDirection(selectedAxis_);
        Math::Vector3d toLast = (lastMouseWorldPos_ - gizmoPosition_).normalized();
        Math::Vector3d toCurrent = (currentMouseWorldPos - gizmoPosition_).normalized();
        
        // Project onto plane perpendicular to axis
        Math::Vector3d projLast = toLast - axisDir * Math::Vector3d::dot(toLast, axisDir);
        Math::Vector3d projCurrent = toCurrent - axisDir * Math::Vector3d::dot(toCurrent, axisDir);
        
        if (projLast.magnitude() > 1e-9 && projCurrent.magnitude() > 1e-9) {
            projLast.normalize();
            projCurrent.normalize();
            
            double dot = Math::Vector3d::dot(projLast, projCurrent);
            dot = std::clamp(dot, -1.0, 1.0);
            double angle = std::acos(dot);
            
            // Determine rotation direction
            Math::Vector3d cross = Math::Vector3d::cross(projLast, projCurrent);
            if (Math::Vector3d::dot(cross, axisDir) < 0) {
                angle = -angle;
            }
            
            // Apply rotation
            Math::Quaterniond rotationDelta = Math::Quaterniond::angleAxis(angle * 180.0 / 3.14159, axisDir);
            gizmoRotation_ = (rotationDelta * gizmoRotation_).normalized();
            
            // Update transform via EditorAPI
            if (targetId_ != 0) {
                Math::Vector3d euler = gizmoRotation_.eulerAngles();
                EditorAPI::SetTransformRotation(targetId_, euler.x, euler.y, euler.z);
            }
        }
        
        lastMouseWorldPos_ = currentMouseWorldPos;
        return true;
    }
    
    // End drag
    if (isDragging_ && Input::GetMouseButtonUp(0)) {
        // Create undo command
        if (targetId_ != 0 && hasUndoState_) {
            auto transformInfo = EditorAPI::GetTransformInfo(targetId_);
            Math::Vector3d newPos(transformInfo.position[0], transformInfo.position[1], transformInfo.position[2]);
            Math::Quaterniond newRot(transformInfo.rotation[0], transformInfo.rotation[1], 
                                     transformInfo.rotation[2], transformInfo.rotation[3]);
            Math::Vector3d newScale(transformInfo.scale[0], transformInfo.scale[1], transformInfo.scale[2]);
            
            // Only create undo command if transform actually changed
            if (Math::Quaterniond::distance(newRot, dragStartTransformRot_) > 1e-6) {
                auto command = std::make_unique<TransformUndoCommand>(
                    targetId_,
                    dragStartTransformPos_, dragStartTransformRot_, dragStartTransformScale_,
                    newPos, newRot, newScale
                );
                UndoSystem::GetInstance().ExecuteCommand(std::move(command));
            }
            hasUndoState_ = false;
        }
        
        isDragging_ = false;
        selectedAxis_ = -1;
        return false;
    }
    
    return isDragging_;
}

bool Gizmo::HandleScaleInteraction(const Math::Matrix4d& viewMatrix, const Math::Matrix4d& projMatrix) {
    ImGuiIO& io = ImGui::GetIO();
    Math::Matrix4d viewProj = projMatrix * viewMatrix;
    
    ImVec2 mousePos = io.MousePos;
    ImVec2 viewportPos = ImGui::GetWindowPos();
    ImVec2 adjustedMousePos(mousePos.x - viewportPos.x, mousePos.y - viewportPos.y);
    
    // Check for mouse down to start drag
    if (Input::GetMouseButtonDown(0)) {
        // Check if mouse is near any axis cube
        double gizmoSize = 1.0;
        double pickRadius = 0.2; // World units
        
        Math::Vector3d axisX = GetAxisDirection(0);
        Math::Vector3d axisY = GetAxisDirection(1);
        Math::Vector3d axisZ = GetAxisDirection(2);
        
        Math::Vector3d mouseWorldPos = ScreenToWorld(Math::Vector3d(adjustedMousePos.x, adjustedMousePos.y, 0.0), viewProj);
        
        // Check distance to each axis endpoint
        Math::Vector3d endX = gizmoPosition_ + axisX * gizmoSize;
        Math::Vector3d endY = gizmoPosition_ + axisY * gizmoSize;
        Math::Vector3d endZ = gizmoPosition_ + axisZ * gizmoSize;
        
        double distToX = Math::Vector3d::distance(mouseWorldPos, endX);
        double distToY = Math::Vector3d::distance(mouseWorldPos, endY);
        double distToZ = Math::Vector3d::distance(mouseWorldPos, endZ);
        
        bool nearAnyCube = distToX < pickRadius || distToY < pickRadius || distToZ < pickRadius;
        
        if (nearAnyCube) {
            // Save initial transform state for undo
            if (targetId_ != 0 && !hasUndoState_) {
                auto transformInfo = EditorAPI::GetTransformInfo(targetId_);
                dragStartTransformPos_ = Math::Vector3d(transformInfo.position[0], transformInfo.position[1], transformInfo.position[2]);
                dragStartTransformRot_ = Math::Quaterniond(transformInfo.rotation[0], transformInfo.rotation[1], 
                                                           transformInfo.rotation[2], transformInfo.rotation[3]);
                dragStartTransformScale_ = Math::Vector3d(transformInfo.scale[0], transformInfo.scale[1], transformInfo.scale[2]);
                hasUndoState_ = true;
            }
        }
        
        if (distToX < pickRadius) {
            selectedAxis_ = 0;
            isDragging_ = true;
            dragStartPos_ = gizmoScale_;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        } else if (distToY < pickRadius) {
            selectedAxis_ = 1;
            isDragging_ = true;
            dragStartPos_ = gizmoScale_;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        } else if (distToZ < pickRadius) {
            selectedAxis_ = 2;
            isDragging_ = true;
            dragStartPos_ = gizmoScale_;
            lastMouseWorldPos_ = mouseWorldPos;
            return true;
        }
    }
    
    // Handle dragging
    if (isDragging_ && Input::GetMouseButton(0)) {
        Math::Vector3d currentMouseWorldPos = ScreenToWorld(Math::Vector3d(mousePos.x, mousePos.y, 0.0), viewProj);
        
        // Calculate scale delta along selected axis
        Math::Vector3d axisDir = GetAxisDirection(selectedAxis_);
        Math::Vector3d delta = currentMouseWorldPos - lastMouseWorldPos_;
        double deltaAlongAxis = Math::Vector3d::dot(delta, axisDir);
        
        // Update scale (scale speed factor)
        double scaleSpeed = 0.5;
        gizmoScale_ = dragStartPos_;
        if (selectedAxis_ == 0) {
            gizmoScale_.x += deltaAlongAxis * scaleSpeed;
            gizmoScale_.x = std::max(0.01, gizmoScale_.x);
        } else if (selectedAxis_ == 1) {
            gizmoScale_.y += deltaAlongAxis * scaleSpeed;
            gizmoScale_.y = std::max(0.01, gizmoScale_.y);
        } else {
            gizmoScale_.z += deltaAlongAxis * scaleSpeed;
            gizmoScale_.z = std::max(0.01, gizmoScale_.z);
        }
        
        // Update transform via EditorAPI
        if (targetId_ != 0) {
            EditorAPI::SetTransformScale(targetId_, gizmoScale_.x, gizmoScale_.y, gizmoScale_.z);
        }
        
        lastMouseWorldPos_ = currentMouseWorldPos;
        return true;
    }
    
    // End drag
    if (isDragging_ && Input::GetMouseButtonUp(0)) {
        isDragging_ = false;
        selectedAxis_ = -1;
        return false;
    }
    
    return isDragging_;
}

Math::Vector3d Gizmo::ScreenToWorld(const Math::Vector3d& screenPos, const Math::Matrix4d& viewProjMatrix) {
    // Convert screen coordinates to normalized device coordinates
    // ScreenPos should be in screen space (pixels)
    Math::Matrix4d invViewProj = viewProjMatrix.inverse();
    
    // Get viewport dimensions from stored values
    int vpWidth = viewportWidth_;
    int vpHeight = viewportHeight_;
    
    if (vpWidth <= 0) vpWidth = 1920; // Fallback
    if (vpHeight <= 0) vpHeight = 1080; // Fallback
    
    // Convert to NDC (-1 to 1)
    double ndcX = (screenPos.x / static_cast<double>(vpWidth)) * 2.0 - 1.0;
    double ndcY = 1.0 - (screenPos.y / static_cast<double>(vpHeight)) * 2.0; // Invert Y
    double ndcZ = screenPos.z; // Depth
    
    Math::Vector3d ndc(ndcX, ndcY, ndcZ);
    Math::Vector3d worldPos = invViewProj * ndc;
    
    return worldPos;
}

Math::Vector3d Gizmo::WorldToScreen(const Math::Vector3d& worldPos, const Math::Matrix4d& viewProjMatrix) {
    // Transform world position to clip space
    // Note: Matrix4d uses column-major order, so we need to use the correct multiplication
    // For a point, we need to use homogeneous coordinates (w=1)
    double x = worldPos.x;
    double y = worldPos.y;
    double z = worldPos.z;
    double w = 1.0;
    
    // Multiply by view-projection matrix
    double clipX = viewProjMatrix.m[0] * x + viewProjMatrix.m[4] * y + viewProjMatrix.m[8] * z + viewProjMatrix.m[12] * w;
    double clipY = viewProjMatrix.m[1] * x + viewProjMatrix.m[5] * y + viewProjMatrix.m[9] * z + viewProjMatrix.m[13] * w;
    double clipZ = viewProjMatrix.m[2] * x + viewProjMatrix.m[6] * y + viewProjMatrix.m[10] * z + viewProjMatrix.m[14] * w;
    double clipW = viewProjMatrix.m[3] * x + viewProjMatrix.m[7] * y + viewProjMatrix.m[11] * z + viewProjMatrix.m[15] * w;
    
    // Perspective divide
    if (std::abs(clipW) > 1e-9) {
        clipX /= clipW;
        clipY /= clipW;
        clipZ /= clipW;
    }
    
    // Convert to screen coordinates using viewport dimensions
    double screenX = (clipX + 1.0) * 0.5 * viewportWidth_;
    double screenY = (1.0 - (clipY + 1.0) * 0.5) * viewportHeight_; // Invert Y
    double screenZ = clipZ;
    
    return Math::Vector3d(screenX, screenY, screenZ);
}

Math::Vector3d Gizmo::GetAxisDirection(int axis) const {
    // Get axis direction in world space based on mode
    Math::Vector3d axisDir;
    
    if (mode_ == Mode::Local) {
        // Use object's local rotation
        if (axis == 0) { // X axis
            axisDir = gizmoRotation_.rotate(Math::Vector3d::right);
        } else if (axis == 1) { // Y axis
            axisDir = gizmoRotation_.rotate(Math::Vector3d::up);
        } else { // Z axis
            axisDir = gizmoRotation_.rotate(Math::Vector3d::forward);
        }
    } else {
        // Use world axes
        if (axis == 0) {
            axisDir = Math::Vector3d::right;
        } else if (axis == 1) {
            axisDir = Math::Vector3d::up;
        } else {
            axisDir = Math::Vector3d::forward;
        }
    }
    
    return axisDir.normalized();
}

void Gizmo::GetViewportDimensions(int& width, int& height) const {
    width = viewportWidth_;
    height = viewportHeight_;
}

} // namespace UI
} // namespace Engine
