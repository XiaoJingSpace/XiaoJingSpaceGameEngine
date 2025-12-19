#include "SceneViewPanel.h"
#include "SelectionManager.h"
#include "Gizmo.h"
#include "ImGuizmoWrapper.h"
#include "UndoCommands.h"
#include "UndoSystem.h"
#include "../../../Systems/Input/Input.h"
#include "../../../Systems/Input/InputManager.h"
#include "../../../Systems/Physics/PhysicsQueries.h"
#include "../../../Core/Math/Vector3d.h"
#include "../../../Core/Math/Quaterniond.h"
#include "../../../Core/Math/Matrix4d.h"
#include "../../../Application/Application.h"
#include "../../../Core/Scene/Scene.h"
#include "../../../Core/GameObject/GameObject.h"
#include "../../../Core/Log.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <cmath>
#include <memory>
#include <algorithm>
#include <limits>

namespace Engine {
namespace UI {

SceneViewPanel::SceneViewPanel() {
    gizmo_ = std::make_unique<Gizmo>();
    imguizmo_ = std::make_unique<ImGuizmoWrapper>();
    
    // Initialize camera targets
    targetCameraPosition_ = cameraPosition_;
    targetCameraTarget_ = cameraTarget_;
    targetCameraDistance_ = cameraDistance_;
}

void SceneViewPanel::Render() {
    ImGui::Begin(title_.c_str());
    
    // Toolbar
    RenderToolbar();
    
    ImGui::Separator();
    
    // Viewport
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    if (canvasSize.x < 50.0f) canvasSize.x = 50.0f;
    if (canvasSize.y < 50.0f) canvasSize.y = 50.0f;
    
    // Render overlays
    RenderOverlays();
    
    // Render context menu
    RenderContextMenu();
    
    // Store viewport info
    viewportX_ = static_cast<int>(canvasPos.x);
    viewportY_ = static_cast<int>(canvasPos.y);
    viewportWidth_ = static_cast<int>(canvasSize.x);
    viewportHeight_ = static_cast<int>(canvasSize.y);
    
    // Draw viewport background
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImU32 bgColor = IM_COL32(50, 50, 50, 255);
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), bgColor);
    
    // Draw grid
    if (showGrid_) {
        RenderGrid();
    }
    
    // Handle input
    HandleCameraInput();
    
    // Handle object selection
    HandleObjectSelection();
    
    // Render gizmo for selected object
    EntityID selectedId = SelectionManager::GetInstance().GetSelected();
    if (selectedId != 0 && showGizmos_) {
        RenderGizmo(selectedId);
    }
    
    // Render selection outline
    if (selectedId != 0 && showSelectionOutline_) {
        RenderSelectionOutline(selectedId);
    }
    
    // Placeholder text
    ImGui::SetCursorPos(ImVec2(canvasPos.x - ImGui::GetWindowPos().x + 10, 
                                canvasPos.y - ImGui::GetWindowPos().y + 10));
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.5f), "Scene View");
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.5f), "Right-click + drag: Rotate");
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.5f), "Middle-click + drag: Pan");
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.5f), "Scroll: Zoom");
    
    ImGui::End();
}

void SceneViewPanel::RenderToolbar() {
    // Gizmo mode buttons
    const char* translateIcon = gizmoMode_ == GizmoMode::Translate ? "T" : "t";
    const char* rotateIcon = gizmoMode_ == GizmoMode::Rotate ? "R" : "r";
    const char* scaleIcon = gizmoMode_ == GizmoMode::Scale ? "S" : "s";
    
    if (ImGui::Button(translateIcon)) {
        gizmoMode_ = GizmoMode::Translate;
        if (imguizmo_) {
            imguizmo_->SetOperation(ImGuizmoWrapper::Operation::Translate);
        }
    }
    ImGui::SameLine();
    
    if (ImGui::Button(rotateIcon)) {
        gizmoMode_ = GizmoMode::Rotate;
        if (imguizmo_) {
            imguizmo_->SetOperation(ImGuizmoWrapper::Operation::Rotate);
        }
    }
    ImGui::SameLine();
    
    if (ImGui::Button(scaleIcon)) {
        gizmoMode_ = GizmoMode::Scale;
        if (imguizmo_) {
            imguizmo_->SetOperation(ImGuizmoWrapper::Operation::Scale);
        }
    }
    
    ImGui::SameLine();
    
    // Gizmo space toggle (Local/World)
    if (ImGui::Button(gizmoWorldSpace_ ? "Global" : "Local")) {
        gizmoWorldSpace_ = !gizmoWorldSpace_;
        if (imguizmo_) {
            imguizmo_->SetMode(gizmoWorldSpace_ ? ImGuizmoWrapper::Mode::World : ImGuizmoWrapper::Mode::Local);
        }
    }
    
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // View options
    ImGui::Checkbox("Grid", &showGrid_);
    ImGui::SameLine();
    ImGui::Checkbox("Gizmos", &showGizmos_);
    ImGui::SameLine();
    ImGui::Checkbox("2D", &is2DMode_);
    ImGui::SameLine();
    ImGui::Checkbox("Fly Mode", &flyModeEnabled_);
    
    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();
    
    // Camera speed
    ImGui::Text("Speed:");
    ImGui::SameLine();
    ImGui::PushItemWidth(80.0f);
    ImGui::SliderFloat("##CameraSpeed", &cameraSpeed_, 0.1f, 5.0f);
    ImGui::PopItemWidth();
    
    // View mode dropdown
    ImGui::SameLine();
    const char* viewModes[] = { "Perspective", "ISO", "Orthographic" };
    int currentViewMode = static_cast<int>(viewMode_);
    if (ImGui::Combo("View", &currentViewMode, viewModes, IM_ARRAYSIZE(viewModes))) {
        viewMode_ = static_cast<ViewMode>(currentViewMode);
        UpdateViewMode();
    }
    
    // Scene settings button
    ImGui::SameLine();
    if (ImGui::Button("Settings")) {
        ImGui::OpenPopup("SceneSettings");
    }
    
    // Scene settings popup
    if (ImGui::BeginPopup("SceneSettings")) {
        RenderSceneSettingsMenu();
        ImGui::EndPopup();
    }
}

void SceneViewPanel::HandleCameraInput() {
    ImGuiIO& io = ImGui::GetIO();
    
    // Check if viewport is hovered
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    ImVec2 mousePos = io.MousePos;
    
    bool isHovered = (mousePos.x >= canvasPos.x && mousePos.x <= canvasPos.x + canvasSize.x &&
                      mousePos.y >= canvasPos.y && mousePos.y <= canvasPos.y + canvasSize.y);
    
    if (!isHovered) {
        isRightMouseDown_ = false;
        isMiddleMouseDown_ = false;
        isDragging_ = false;
        return;
    }
    
    // Update input from ImGui
    Input::InputManager::GetInstance().UpdateFromImGui();
    
    // Handle Fly mode (WASD flight control)
    if (flyModeEnabled_ && isHovered) {
        HandleFlyModeInput();
        return;
    }
    
    // Right-click + drag: Rotate camera (Orbit)
    bool rightMouseDown = Input::GetMouseButton(1);
    if (rightMouseDown && !isRightMouseDown_) {
        isRightMouseDown_ = true;
        isDragging_ = true;
        lastMousePos_.x = static_cast<double>(mousePos.x);
        lastMousePos_.y = static_cast<double>(mousePos.y);
    } else if (!rightMouseDown && isRightMouseDown_) {
        isRightMouseDown_ = false;
        isDragging_ = false;
    }
    
    if (isRightMouseDown_ && isDragging_) {
        double deltaX = static_cast<double>(mousePos.x) - lastMousePos_.x;
        double deltaY = static_cast<double>(mousePos.y) - lastMousePos_.y;
        
        cameraYaw_ += static_cast<float>(deltaX * 0.01);
        cameraPitch_ += static_cast<float>(deltaY * 0.01);
        
        // Clamp pitch
        const float maxPitch = 89.0f * 3.14159f / 180.0f;
        cameraPitch_ = std::max(-maxPitch, std::min(maxPitch, cameraPitch_));
        
        lastMousePos_.x = static_cast<double>(mousePos.x);
        lastMousePos_.y = static_cast<double>(mousePos.y);
    }
    
    // Middle-click + drag: Pan camera
    bool middleMouseDown = Input::GetMouseButton(2);
    if (middleMouseDown && !isMiddleMouseDown_) {
        isMiddleMouseDown_ = true;
        isDragging_ = true;
        lastMousePos_.x = static_cast<double>(mousePos.x);
        lastMousePos_.y = static_cast<double>(mousePos.y);
    } else if (!middleMouseDown && isMiddleMouseDown_) {
        isMiddleMouseDown_ = false;
        isDragging_ = false;
    }
    
    if (isMiddleMouseDown_ && isDragging_) {
        double deltaX = static_cast<double>(mousePos.x) - lastMousePos_.x;
        double deltaY = static_cast<double>(mousePos.y) - lastMousePos_.y;
        
        // Pan speed based on camera distance and speed multiplier
        float panSpeed = cameraDistance_ * 0.001f * cameraSpeed_;
        cameraPanX_ += static_cast<float>(deltaX * panSpeed);
        cameraPanY_ -= static_cast<float>(deltaY * panSpeed);  // Invert Y
        
        lastMousePos_.x = static_cast<double>(mousePos.x);
        lastMousePos_.y = static_cast<double>(mousePos.y);
    }
    
    // Scroll: Zoom in/out
    Math::Vector3d scrollDelta = Input::GetMouseScrollDelta();
    if (std::abs(scrollDelta.y) > 0.001) {
        float zoomSpeed = 0.1f * cameraSpeed_;
        cameraDistance_ *= (1.0f - static_cast<float>(scrollDelta.y) * zoomSpeed);
        cameraDistance_ = std::max(0.1f, std::min(1000.0f, cameraDistance_));
    }
    
    // F key: Focus on selected object (only if not using gizmo)
    bool gizmoInUse = false;
    if (imguizmo_ && imguizmo_->IsAvailable()) {
        gizmoInUse = imguizmo_->IsUsing();
    } else if (gizmo_) {
        gizmoInUse = gizmo_->IsUsing();
    }
    
    if (Input::GetKeyDown(Input::KeyCode::F) && !gizmoInUse) {
        FrameSelected();
    }
    
    // Lock view to selected
    if (lockViewToSelected_) {
        EntityID selectedId = SelectionManager::GetInstance().GetSelected();
        if (selectedId != 0) {
            auto transformInfo = EditorAPI::GetTransformInfo(selectedId);
            cameraTarget_.x = transformInfo.position[0];
            cameraTarget_.y = transformInfo.position[1];
            cameraTarget_.z = transformInfo.position[2];
            cameraPanX_ = 0.0f;
            cameraPanY_ = 0.0f;
        }
    }
    
    // Update camera position based on orbit angles
    float cosPitch = std::cos(cameraPitch_);
    float sinPitch = std::sin(cameraPitch_);
    float cosYaw = std::cos(cameraYaw_);
    float sinYaw = std::sin(cameraYaw_);
    
    cameraPosition_.x = cameraTarget_.x + cameraPanX_ + cameraDistance_ * cosPitch * sinYaw;
    cameraPosition_.y = cameraTarget_.y + cameraPanY_ + cameraDistance_ * sinPitch;
    cameraPosition_.z = cameraTarget_.z + cameraDistance_ * cosPitch * cosYaw;
    
    // Update target for smooth interpolation
    if (useSmoothCamera_) {
        targetCameraPosition_ = cameraPosition_;
        targetCameraTarget_ = cameraTarget_;
        targetCameraDistance_ = cameraDistance_;
    }
}

void SceneViewPanel::UpdateCameraSmooth() {
    if (!useSmoothCamera_) {
        return;
    }
    
    // Smooth interpolation factor
    float lerpFactor = 0.1f;  // Adjust for smoother/faster interpolation
    
    // Interpolate camera position
    cameraPosition_ = Math::Vector3d::lerp(cameraPosition_, targetCameraPosition_, lerpFactor);
    cameraTarget_ = Math::Vector3d::lerp(cameraTarget_, targetCameraTarget_, lerpFactor);
    cameraDistance_ = cameraDistance_ + (targetCameraDistance_ - cameraDistance_) * lerpFactor;
}

void SceneViewPanel::RenderGizmo(EntityID selectedId) {
    if (!gizmo_) return;
    
    Gizmo::Operation op = Gizmo::Operation::Translate;
    switch (gizmoMode_) {
        case GizmoMode::Translate:
            op = Gizmo::Operation::Translate;
            break;
        case GizmoMode::Rotate:
            op = Gizmo::Operation::Rotate;
            break;
        case GizmoMode::Scale:
            op = Gizmo::Operation::Scale;
            break;
        default:
            return;
    }
    
    // Get view and projection matrices from Scene View camera
    Math::Matrix4d viewMatrix = GetViewMatrix();
    Math::Matrix4d projMatrix = GetProjectionMatrix();
    
    // Pass viewport dimensions to gizmo for proper coordinate conversion
    gizmo_->Render(selectedId, op, Gizmo::Mode::Local, viewMatrix, projMatrix, viewportWidth_, viewportHeight_);
    
    // Gizmo manipulation is handled internally by Gizmo class via EditorAPI
    // Transform updates happen automatically when gizmo is dragged
}

void SceneViewPanel::HandleObjectSelection() {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    ImVec2 mousePos = io.MousePos;
    
    bool isHovered = (mousePos.x >= canvasPos.x && mousePos.x <= canvasPos.x + canvasSize.x &&
                      mousePos.y >= canvasPos.y && mousePos.y <= canvasPos.y + canvasSize.y);
    
    // Check if gizmo is being used (either ImGuizmo or fallback)
    bool gizmoInUse = false;
    if (imguizmo_ && imguizmo_->IsAvailable()) {
        gizmoInUse = imguizmo_->IsUsing();
    } else if (gizmo_) {
        gizmoInUse = gizmo_->IsUsing();
    }
    
    // Handle box selection (Alt+Left drag)
    bool altPressed = Input::GetKey(Input::KeyCode::LeftAlt) || Input::GetKey(Input::KeyCode::RightAlt);
    if (altPressed && Input::GetMouseButtonDown(0) && isHovered && !io.WantCaptureMouse && !gizmoInUse) {
        isBoxSelecting_ = true;
        boxSelectStart_.x = static_cast<double>(mousePos.x);
        boxSelectStart_.y = static_cast<double>(mousePos.y);
        boxSelectEnd_ = boxSelectStart_;
        isLeftMouseDown_ = true;
    }
    
    if (isBoxSelecting_ && Input::GetMouseButton(0)) {
        boxSelectEnd_.x = static_cast<double>(mousePos.x);
        boxSelectEnd_.y = static_cast<double>(mousePos.y);
        HandleBoxSelection();
    }
    
    if (isBoxSelecting_ && Input::GetMouseButtonUp(0)) {
        isBoxSelecting_ = false;
        isLeftMouseDown_ = false;
    }
    
    // Handle single/multi click selection
    if (Input::GetMouseButtonDown(0) && isHovered && !io.WantCaptureMouse && !gizmoInUse && !altPressed) {
        isLeftMouseDown_ = true;
        
        // Calculate mouse ray
        Math::Vector3d rayDirection = CalculateMouseRay(mousePos);
        
        // Perform raycast using PhysicsQueries
        Systems::Physics::RaycastHit hitInfo;
        double maxDistance = 10000.0;
        
        bool ctrlPressed = Input::GetKey(Input::KeyCode::LeftControl) || Input::GetKey(Input::KeyCode::RightControl);
        bool shiftPressed = Input::GetKey(Input::KeyCode::LeftShift) || Input::GetKey(Input::KeyCode::RightShift);
        
        if (Systems::Physics::PhysicsQueries::Raycast(cameraPosition_, rayDirection, hitInfo, maxDistance)) {
            // Found a hit - get GameObject from hit info
            if (hitInfo.gameObject) {
                EntityID entityId = static_cast<EntityID>(hitInfo.gameObject->GetEntity());
                
                if (ctrlPressed || shiftPressed) {
                    // Multi-select: toggle selection
                    if (SelectionManager::GetInstance().IsSelected(entityId)) {
                        SelectionManager::GetInstance().RemoveFromSelection(entityId);
                    } else {
                        SelectionManager::GetInstance().AddToSelection(entityId);
                    }
                } else {
                    // Single select
                    SelectionManager::GetInstance().SetSelected(entityId);
                }
                return;
            }
        }
        
        // Fallback: If no physics hit, try simple distance-based selection
        auto* scene = Application::Get().GetScene();
        if (scene) {
            const auto& allGameObjects = scene->GetAllGameObjects();
            
            double closestDistance = std::numeric_limits<double>::max();
            Core::GameObject* closestObject = nullptr;
            
            for (auto* gameObject : allGameObjects) {
                if (!gameObject || !gameObject->IsActive()) {
                    continue;
                }
                
                auto* transform = gameObject->GetTransform();
                if (transform) {
                    Math::Vector3d objPos = transform->GetWorldPosition();
                    Math::Vector3d toObj = objPos - cameraPosition_;
                    double distance = toObj.magnitude();
                    
                    if (distance < closestDistance && distance < 100.0) {
                        Math::Vector3d toObjNormalized = toObj.normalized();
                        double dot = Math::Vector3d::dot(rayDirection, toObjNormalized);
                        if (dot > 0.9) {
                            closestDistance = distance;
                            closestObject = gameObject;
                        }
                    }
                }
            }
            
            if (closestObject) {
                EntityID entityId = static_cast<EntityID>(closestObject->GetEntity());
                
                if (ctrlPressed || shiftPressed) {
                    if (SelectionManager::GetInstance().IsSelected(entityId)) {
                        SelectionManager::GetInstance().RemoveFromSelection(entityId);
                    } else {
                        SelectionManager::GetInstance().AddToSelection(entityId);
                    }
                } else {
                    SelectionManager::GetInstance().SetSelected(entityId);
                }
                return;
            }
        }
        
        // No hit - clear selection if clicking empty space (unless Ctrl/Shift is held)
        if (!ctrlPressed && !shiftPressed) {
            SelectionManager::GetInstance().ClearSelection();
        }
    }
    
    if (Input::GetMouseButtonUp(0)) {
        isLeftMouseDown_ = false;
    }
}

void SceneViewPanel::HandleBoxSelection() {
    if (!isBoxSelecting_) {
        return;
    }
    
    // Calculate box bounds in screen space
    double minX = std::min(boxSelectStart_.x, boxSelectEnd_.x);
    double maxX = std::max(boxSelectStart_.x, boxSelectEnd_.x);
    double minY = std::min(boxSelectStart_.y, boxSelectEnd_.y);
    double maxY = std::max(boxSelectStart_.y, boxSelectEnd_.y);
    
    // Draw selection box
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (drawList) {
        ImVec2 min(static_cast<float>(minX), static_cast<float>(minY));
        ImVec2 max(static_cast<float>(maxX), static_cast<float>(maxY));
        drawList->AddRect(min, max, IM_COL32(100, 150, 255, 255), 0.0f, 0, 2.0f);
        drawList->AddRectFilled(min, max, IM_COL32(100, 150, 255, 30));
    }
    
    // Find all objects within the box
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return;
    }
    
    std::vector<EntityID> selectedInBox;
    const auto& allGameObjects = scene->GetAllGameObjects();
    
    Math::Matrix4d viewMatrix = GetViewMatrix();
    Math::Matrix4d projMatrix = GetProjectionMatrix();
    Math::Matrix4d viewProj = projMatrix * viewMatrix;
    
    for (auto* gameObject : allGameObjects) {
        if (!gameObject || !gameObject->IsActive()) {
            continue;
        }
        
        auto* transform = gameObject->GetTransform();
        if (transform) {
            Math::Vector3d worldPos = transform->GetWorldPosition();
            
            // Convert world position to screen space
            Math::Vector3d screenPos;
            double x = worldPos.x, y = worldPos.y, z = worldPos.z, w = 1.0;
            
            // Transform to clip space
            double clipX = viewProj.m[0] * x + viewProj.m[4] * y + viewProj.m[8] * z + viewProj.m[12] * w;
            double clipY = viewProj.m[1] * x + viewProj.m[5] * y + viewProj.m[9] * z + viewProj.m[13] * w;
            double clipZ = viewProj.m[2] * x + viewProj.m[6] * y + viewProj.m[10] * z + viewProj.m[14] * w;
            double clipW = viewProj.m[3] * x + viewProj.m[7] * y + viewProj.m[11] * z + viewProj.m[15] * w;
            
            if (std::abs(clipW) > 1e-9) {
                clipX /= clipW;
                clipY /= clipW;
                
                // Convert to screen coordinates
                double screenX = (clipX + 1.0) * 0.5 * viewportWidth_;
                double screenY = (1.0 - (clipY + 1.0) * 0.5) * viewportHeight_;
                
                // Check if object is within selection box
                if (screenX >= minX && screenX <= maxX && screenY >= minY && screenY <= maxY) {
                    EntityID entityId = static_cast<EntityID>(gameObject->GetEntity());
                    selectedInBox.push_back(entityId);
                }
            }
        }
    }
    
    // Update selection
    if (!selectedInBox.empty()) {
        SelectionManager::GetInstance().SetSelectedObjects(selectedInBox);
    }
}

Math::Vector3d SceneViewPanel::CalculateMouseRay(const ImVec2& mousePos) const {
    // Convert mouse position to normalized device coordinates (-1 to 1)
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    float normalizedX = ((mousePos.x - canvasPos.x) / canvasSize.x) * 2.0f - 1.0f;
    float normalizedY = 1.0f - ((mousePos.y - canvasPos.y) / canvasSize.y) * 2.0f; // Invert Y
    
    // Get view and projection matrices
    Math::Matrix4d viewMatrix = GetViewMatrix();
    Math::Matrix4d projMatrix = GetProjectionMatrix();
    
    // Calculate inverse view-projection matrix
    Math::Matrix4d viewProj = projMatrix * viewMatrix;
    Math::Matrix4d invViewProj = viewProj.inverse();
    
    // Create near and far points in NDC
    Math::Vector3d nearPoint(normalizedX, normalizedY, -1.0);
    Math::Vector3d farPoint(normalizedX, normalizedY, 1.0);
    
    // Transform to world space
    Math::Vector3d worldNear = invViewProj * nearPoint;
    Math::Vector3d worldFar = invViewProj * farPoint;
    
    // Calculate ray direction
    Math::Vector3d rayDirection = (worldFar - worldNear).normalized();
    
    return rayDirection;
}

Math::Matrix4d SceneViewPanel::GetViewMatrix() const {
    // Calculate camera forward, right, and up vectors
    Math::Vector3d forward = (cameraTarget_ - cameraPosition_).normalized();
    Math::Vector3d right = Math::Vector3d::Cross(forward, Math::Vector3d::up).normalized();
    Math::Vector3d up = Math::Vector3d::Cross(right, forward).normalized();
    
    // Create view matrix (inverse of camera transform)
    Math::Matrix4d view;
    view.setIdentity();
    
    // Set rotation part (inverse rotation)
    view.m[0] = right.x;    view.m[4] = right.y;    view.m[8] = right.z;
    view.m[1] = up.x;       view.m[5] = up.y;       view.m[9] = up.z;
    view.m[2] = -forward.x; view.m[6] = -forward.y; view.m[10] = -forward.z;
    
    // Set translation part (inverse translation)
    view.m[12] = -(right.x * cameraPosition_.x + right.y * cameraPosition_.y + right.z * cameraPosition_.z);
    view.m[13] = -(up.x * cameraPosition_.x + up.y * cameraPosition_.y + up.z * cameraPosition_.z);
    view.m[14] = -(-forward.x * cameraPosition_.x - forward.y * cameraPosition_.y - forward.z * cameraPosition_.z);
    
    return view;
}

Math::Matrix4d SceneViewPanel::GetProjectionMatrix() const {
    float aspect = static_cast<float>(viewportWidth_) / static_cast<float>(viewportHeight_);
    if (aspect < 0.01f) {
        aspect = 1.0f;
    }
    
    Math::Matrix4d proj;
    proj.setZero();
    
    // Use orthographic projection for ISO and Orthographic modes
    if (viewMode_ == ViewMode::ISO || viewMode_ == ViewMode::Orthographic) {
        float orthoSize = gridSize_ * 2.0f; // Use grid size for orthographic size
        float left = -orthoSize * aspect;
        float right = orthoSize * aspect;
        float bottom = -orthoSize;
        float top = orthoSize;
        
        // Create orthographic projection matrix
        proj.m[0] = 2.0 / (right - left);
        proj.m[5] = 2.0 / (top - bottom);
        proj.m[10] = -2.0 / (cameraFar_ - cameraNear_);
        proj.m[12] = -(right + left) / (right - left);
        proj.m[13] = -(top + bottom) / (top - bottom);
        proj.m[14] = -(cameraFar_ + cameraNear_) / (cameraFar_ - cameraNear_);
        proj.m[15] = 1.0;
    } else {
        // Perspective projection
        float fovRad = cameraFOV_ * 3.14159f / 180.0f;
        float f = 1.0f / std::tan(fovRad * 0.5f);
        
        proj.m[0] = f / aspect;
        proj.m[5] = f;
        proj.m[10] = (cameraFar_ + cameraNear_) / (cameraNear_ - cameraFar_);
        proj.m[11] = -1.0;
        proj.m[14] = (2.0 * cameraFar_ * cameraNear_) / (cameraNear_ - cameraFar_);
    }
    
    return proj;
}

void SceneViewPanel::RenderGrid() {
    if (!showGrid_) {
        return;
    }
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    // Draw grid lines using configurable grid size
    ImU32 gridColor = IM_COL32(100, 100, 100, 255);
    ImU32 subGridColor = IM_COL32(50, 50, 50, 255);
    
    float startX = canvasPos.x;
    float startY = canvasPos.y;
    float endX = canvasPos.x + canvasSize.x;
    float endY = canvasPos.y + canvasSize.y;
    
    // Calculate grid cell size in screen space
    // Project grid size to screen space (simplified)
    float screenGridSize = gridSize_ * 10.0f; // Scale factor
    float subGridSize = screenGridSize / gridSubdivisions_;
    
    // Center of viewport
    ImVec2 center = ImVec2(startX + canvasSize.x * 0.5f, startY + canvasSize.y * 0.5f);
    
    // Draw subdivision lines (lighter)
    int subGridCount = static_cast<int>(gridSubdivisions_) * 5;
    for (int i = -subGridCount; i <= subGridCount; ++i) {
        float x = center.x + (i * subGridSize);
        if (x >= startX && x <= endX) {
            drawList->AddLine(ImVec2(x, startY), ImVec2(x, endY), subGridColor);
        }
        
        float y = center.y + (i * subGridSize);
        if (y >= startY && y <= endY) {
            drawList->AddLine(ImVec2(startX, y), ImVec2(endX, y), subGridColor);
        }
    }
    
    // Draw main grid lines (darker)
    int gridCount = 20;
    for (int i = -gridCount; i <= gridCount; ++i) {
        float x = center.x + (i * screenGridSize);
        if (x >= startX && x <= endX) {
            drawList->AddLine(ImVec2(x, startY), ImVec2(x, endY), gridColor, 1.5f);
        }
        
        float y = center.y + (i * screenGridSize);
        if (y >= startY && y <= endY) {
            drawList->AddLine(ImVec2(startX, y), ImVec2(endX, y), gridColor, 1.5f);
        }
    }
    
    // Draw center axes
    ImU32 axisXColor = IM_COL32(200, 50, 50, 255);  // Red X axis
    ImU32 axisYColor = IM_COL32(50, 200, 50, 255);  // Green Y axis
    ImU32 axisZColor = IM_COL32(50, 50, 200, 255);  // Blue Z axis
    
    // X axis (horizontal)
    drawList->AddLine(ImVec2(startX, center.y), ImVec2(endX, center.y), axisXColor, 2.0f);
    // Y axis (vertical)
    drawList->AddLine(ImVec2(center.x, startY), ImVec2(center.x, endY), axisYColor, 2.0f);
}

void SceneViewPanel::GetViewportSize(int* width, int* height) const {
    if (width) *width = viewportWidth_;
    if (height) *height = viewportHeight_;
}

void SceneViewPanel::GetViewportPos(int* x, int* y) const {
    if (x) *x = viewportX_;
    if (y) *y = viewportY_;
}

void SceneViewPanel::RenderSceneSettingsMenu() {
    ImGui::Text("Scene View Settings");
    ImGui::Separator();
    
    // View mode
    ImGui::Text("View Mode:");
    const char* viewModes[] = { "Perspective", "ISO", "Orthographic" };
    int currentMode = static_cast<int>(viewMode_);
    if (ImGui::Combo("##ViewMode", &currentMode, viewModes, IM_ARRAYSIZE(viewModes))) {
        viewMode_ = static_cast<ViewMode>(currentMode);
        UpdateViewMode();
    }
    
    ImGui::Separator();
    
    // Grid settings
    ImGui::Text("Grid Settings:");
    ImGui::Checkbox("Show Grid", &showGrid_);
    if (showGrid_) {
        ImGui::Indent();
        ImGui::DragFloat("Grid Size", &gridSize_, 0.1f, 0.1f, 100.0f);
        ImGui::DragFloat("Subdivisions", &gridSubdivisions_, 1.0f, 1.0f, 100.0f);
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    // Gizmo settings
    ImGui::Text("Gizmo Settings:");
    ImGui::Checkbox("Show Gizmos", &showGizmos_);
    if (showGizmos_) {
        ImGui::Indent();
        ImGui::Checkbox("Show Icons", &showGizmoIcons_);
        ImGui::Checkbox("Show Labels", &showGizmoLabels_);
        ImGui::DragFloat("Gizmo Size", &gizmoSize_, 0.1f, 0.1f, 5.0f);
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    // Selection outline settings
    ImGui::Text("Selection:");
    ImGui::Checkbox("Show Outline", &showSelectionOutline_);
    if (showSelectionOutline_) {
        ImGui::Indent();
        ImGui::DragFloat("Outline Width", &selectionOutlineWidth_, 0.1f, 1.0f, 10.0f);
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    // Camera settings
    ImGui::Text("Camera Settings:");
    ImGui::DragFloat("FOV", &cameraFOV_, 1.0f, 10.0f, 120.0f);
    ImGui::DragFloat("Near Plane", &cameraNear_, 0.01f, 0.01f, 10.0f);
    ImGui::DragFloat("Far Plane", &cameraFar_, 10.0f, 10.0f, 10000.0f);
    ImGui::DragFloat("Speed", &cameraSpeed_, 0.1f, 0.1f, 10.0f);
}

void SceneViewPanel::UpdateViewMode() {
    // Update camera projection based on view mode
    switch (viewMode_) {
        case ViewMode::Perspective:
            // Perspective projection (default)
            cameraFOV_ = 60.0f;
            break;
        case ViewMode::ISO:
            // Isometric view (orthographic with specific angle)
            cameraFOV_ = 0.0f; // Orthographic
            cameraPitch_ = 30.0f;
            cameraYaw_ = 45.0f;
            break;
        case ViewMode::Orthographic:
            // Orthographic projection
            cameraFOV_ = 0.0f; // Orthographic
            break;
    }
}

void SceneViewPanel::RenderSelectionOutline(EntityID selectedId) {
    if (selectedId == 0) {
        return;
    }
    
    // Get GameObject transform
    auto transformInfo = EditorAPI::GetTransformInfo(selectedId);
    Math::Vector3d position(transformInfo.position[0], transformInfo.position[1], transformInfo.position[2]);
    Math::Vector3d scale(transformInfo.scale[0], transformInfo.scale[1], transformInfo.scale[2]);
    
    // Calculate bounding box (simplified - would use actual mesh bounds)
    Math::Vector3d minBounds = position - scale * 0.5;
    Math::Vector3d maxBounds = position + scale * 0.5;
    
    // Project bounds to screen space
    Math::Matrix4d viewProj = GetProjectionMatrix() * GetViewMatrix();
    
    // Calculate 8 corners of bounding box
    std::vector<Math::Vector3d> corners = {
        Math::Vector3d(minBounds.x, minBounds.y, minBounds.z),
        Math::Vector3d(maxBounds.x, minBounds.y, minBounds.z),
        Math::Vector3d(maxBounds.x, maxBounds.y, minBounds.z),
        Math::Vector3d(minBounds.x, maxBounds.y, minBounds.z),
        Math::Vector3d(minBounds.x, minBounds.y, maxBounds.z),
        Math::Vector3d(maxBounds.x, minBounds.y, maxBounds.z),
        Math::Vector3d(maxBounds.x, maxBounds.y, maxBounds.z),
        Math::Vector3d(minBounds.x, maxBounds.y, maxBounds.z)
    };
    
    // Project to screen
    std::vector<ImVec2> screenCorners;
    for (const auto& corner : corners) {
        Math::Vector4d clipPos = viewProj * Math::Vector4d(corner.x, corner.y, corner.z, 1.0);
        if (std::abs(clipPos.w) > 1e-6) {
            clipPos.x /= clipPos.w;
            clipPos.y /= clipPos.w;
        }
        
        float screenX = (clipPos.x * 0.5f + 0.5f) * viewportWidth_ + viewportX_;
        float screenY = (1.0f - (clipPos.y * 0.5f + 0.5f)) * viewportHeight_ + viewportY_;
        screenCorners.push_back(ImVec2(screenX, screenY));
    }
    
    // Draw outline (wireframe box)
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImU32 outlineColor = IM_COL32(100, 200, 255, 255);
    
    if (screenCorners.size() == 8) {
        // Draw 12 edges of the box
        // Front face
        drawList->AddLine(screenCorners[0], screenCorners[1], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[1], screenCorners[2], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[2], screenCorners[3], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[3], screenCorners[0], outlineColor, selectionOutlineWidth_);
        
        // Back face
        drawList->AddLine(screenCorners[4], screenCorners[5], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[5], screenCorners[6], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[6], screenCorners[7], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[7], screenCorners[4], outlineColor, selectionOutlineWidth_);
        
        // Connecting edges
        drawList->AddLine(screenCorners[0], screenCorners[4], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[1], screenCorners[5], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[2], screenCorners[6], outlineColor, selectionOutlineWidth_);
        drawList->AddLine(screenCorners[3], screenCorners[7], outlineColor, selectionOutlineWidth_);
    }
}

void SceneViewPanel::FrameSelected() {
    EntityID selectedId = SelectionManager::GetInstance().GetSelected();
    if (selectedId != 0) {
        auto transformInfo = EditorAPI::GetTransformInfo(selectedId);
        
        // Calculate bounding box or use default distance
        // For now, use a reasonable default distance
        double objectSize = 5.0;  // Default object size estimate
        
        // Set camera target to object position
        cameraTarget_.x = transformInfo.position[0];
        cameraTarget_.y = transformInfo.position[1];
        cameraTarget_.z = transformInfo.position[2];
        cameraPanX_ = 0.0f;
        cameraPanY_ = 0.0f;
        
        // Calculate appropriate camera distance based on object size
        // Use a distance that shows the object nicely (about 3x the object size)
        cameraDistance_ = static_cast<float>(objectSize * 3.0);
        cameraDistance_ = std::max(1.0f, std::min(1000.0f, cameraDistance_));
        
        // Reset camera angles to front view
        cameraYaw_ = 0.0f;
        cameraPitch_ = 0.3f;  // Slight angle down
        
        // Update target for smooth interpolation if enabled
        if (useSmoothCamera_) {
            targetCameraTarget_ = cameraTarget_;
            targetCameraDistance_ = cameraDistance_;
            targetCameraPosition_ = cameraPosition_;
        }
    }
}

void SceneViewPanel::HandleFlyModeInput() {
    ImGuiIO& io = ImGui::GetIO();
    auto& inputManager = Input::InputManager::GetInstance();
    
    // Calculate forward/right/up vectors from camera rotation
    Math::Vector3d forward = (cameraTarget_ - cameraPosition_).normalized();
    Math::Vector3d right = Math::Vector3d::cross(forward, Math::Vector3d::up).normalized();
    Math::Vector3d up = Math::Vector3d::cross(right, forward).normalized();
    
    float deltaTime = static_cast<float>(io.DeltaTime);
    float speed = flySpeed_ * deltaTime;
    
    // WASD movement
    if (inputManager.IsKeyPressed(Input::KeyCode::W)) {
        cameraPosition_ = cameraPosition_ + forward * speed;
        cameraTarget_ = cameraTarget_ + forward * speed;
    }
    if (inputManager.IsKeyPressed(Input::KeyCode::S)) {
        cameraPosition_ = cameraPosition_ - forward * speed;
        cameraTarget_ = cameraTarget_ - forward * speed;
    }
    if (inputManager.IsKeyPressed(Input::KeyCode::A)) {
        cameraPosition_ = cameraPosition_ - right * speed;
        cameraTarget_ = cameraTarget_ - right * speed;
    }
    if (inputManager.IsKeyPressed(Input::KeyCode::D)) {
        cameraPosition_ = cameraPosition_ + right * speed;
        cameraTarget_ = cameraTarget_ + right * speed;
    }
    
    // Q/E for up/down
    if (inputManager.IsKeyPressed(Input::KeyCode::Q)) {
        cameraPosition_ = cameraPosition_ - up * speed;
        cameraTarget_ = cameraTarget_ - up * speed;
    }
    if (inputManager.IsKeyPressed(Input::KeyCode::E)) {
        cameraPosition_ = cameraPosition_ + up * speed;
        cameraTarget_ = cameraTarget_ + up * speed;
    }
    
    // Mouse look
    if (io.MouseDown[1]) { // Right mouse button
        float sensitivity = 0.5f;
        cameraYaw_ += io.MouseDelta.x * sensitivity;
        cameraPitch_ -= io.MouseDelta.y * sensitivity;
        cameraPitch_ = std::max(-89.0f, std::min(89.0f, cameraPitch_));
        
        // Update camera target based on rotation
        float yawRad = cameraYaw_ * 3.14159f / 180.0f;
        float pitchRad = cameraPitch_ * 3.14159f / 180.0f;
        
        Math::Vector3d direction;
        direction.x = std::cos(pitchRad) * std::sin(yawRad);
        direction.y = std::sin(pitchRad);
        direction.z = std::cos(pitchRad) * std::cos(yawRad);
        
        cameraTarget_ = cameraPosition_ + direction * cameraDistance_;
    }
}

void SceneViewPanel::RenderOverlays() {
    if (!showOverlays_) return;
    
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    
    // Lighting overlay
    if (showLightingOverlay_) {
        ImVec2 overlayPos(canvasPos.x + 10, canvasPos.y + 10);
        ImGui::SetCursorScreenPos(overlayPos);
        ImGui::BeginChild("LightingOverlay", ImVec2(200, 100), true, ImGuiWindowFlags_NoMove);
        ImGui::Text("Lighting Info");
        ImGui::Text("(Lighting overlay not yet fully implemented)");
        ImGui::EndChild();
    }
    
    // Audio overlay
    if (showAudioOverlay_) {
        ImVec2 overlayPos(canvasPos.x + 10, canvasPos.y + 120);
        ImGui::SetCursorScreenPos(overlayPos);
        ImGui::BeginChild("AudioOverlay", ImVec2(200, 100), true, ImGuiWindowFlags_NoMove);
        ImGui::Text("Audio Info");
        ImGui::Text("(Audio overlay not yet fully implemented)");
        ImGui::EndChild();
    }
}

void SceneViewPanel::RenderContextMenu() {
    if (ImGui::BeginPopupContextWindow("SceneViewContextMenu")) {
        if (ImGui::MenuItem("Create Empty GameObject")) {
            // Create empty GameObject
            Core::Log::Info("Create Empty GameObject");
        }
        if (ImGui::MenuItem("Create 3D Object")) {
            ImGui::OpenPopup("Create3DObject");
        }
        if (ImGui::BeginPopup("Create3DObject")) {
            if (ImGui::MenuItem("Cube")) {
                Core::Log::Info("Create Cube");
            }
            if (ImGui::MenuItem("Sphere")) {
                Core::Log::Info("Create Sphere");
            }
            if (ImGui::MenuItem("Plane")) {
                Core::Log::Info("Create Plane");
            }
            ImGui::EndPopup();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Frame Selected")) {
            FrameSelected();
        }
        if (ImGui::MenuItem("Focus on Selection")) {
            FrameSelected();
        }
        ImGui::EndPopup();
    }
}

} // namespace UI
} // namespace Engine
