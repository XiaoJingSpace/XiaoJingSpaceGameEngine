#include "GraphicRaycaster.h"
#include "../../Core/GameObject/GameObject.h"
#include "Canvas.h"
#include "RectTransform.h"
#include <algorithm>

namespace Engine {
namespace Systems {
namespace UI {

GraphicRaycaster::GraphicRaycaster() {
}

GraphicRaycaster::~GraphicRaycaster() {
}

ECS::ComponentTypeId GraphicRaycaster::GetTypeId() const {
    return ECS::GetComponentTypeId<GraphicRaycaster>();
}

void GraphicRaycaster::OnCreate() {
}

void GraphicRaycaster::OnDestroy() {
}

int GraphicRaycaster::Raycast(const Math::Vector2d& screenPos, std::vector<RaycastResult>& results) {
    results.clear();
    
    auto* gameObject = GetGameObject();
    if (!gameObject) {
        return 0;
    }
    
    // Get Canvas
    Canvas* canvas = gameObject->GetComponent<Canvas>();
    if (!canvas) {
        return 0;
    }
    
    // Convert screen position to canvas space
    // For Screen Space - Overlay canvas, screenPos is already in canvas space
    // For Screen Space - Camera or World Space canvas, we need to convert using camera
    Math::Vector2d canvasPos = screenPos;
    
    // Traverse all UI elements in the canvas hierarchy
    std::function<void(Core::GameObject*)> traverseHierarchy = [&](Core::GameObject* obj) {
        if (!obj || !obj->IsActive()) {
            return;
        }
        
        // Check if this GameObject has a RectTransform and is raycastable
        RectTransform* rectTransform = obj->GetComponent<RectTransform>();
        if (!rectTransform) {
            // Continue to children even without RectTransform
            for (size_t i = 0; i < obj->GetChildCount(); ++i) {
                traverseHierarchy(obj->GetChild(i));
            }
            return;
        }
        
        // Get the rect in canvas space
        RectTransform::Rect rect = rectTransform->GetRect();
        
        // Get anchored position (center of rect in parent space)
        Math::Vector2d anchoredPos = rectTransform->GetAnchoredPosition();
        Math::Vector2d rectSize = rect.size;
        Math::Vector2d pivot = rectTransform->GetPivot();
        
        // Calculate rect bounds in canvas space
        // Account for pivot offset
        Math::Vector2d rectMin = anchoredPos - rectSize * pivot;
        Math::Vector2d rectMax = anchoredPos + rectSize * (Math::Vector2d(1.0, 1.0) - pivot);
        
        // Check if screenPos is within the rect bounds
        // For now, use simple axis-aligned bounds check
        // Full implementation would account for rotation and scale transformations
        if (canvasPos.x >= rectMin.x && canvasPos.x <= rectMax.x &&
            canvasPos.y >= rectMin.y && canvasPos.y <= rectMax.y) {
            
            // Check if this element is raycastable
            // Get CanvasRenderer to check if it's raycastable
            CanvasRenderer* renderer = obj->GetComponent<CanvasRenderer>();
            bool isRaycastable = true;  // Default to true
            
            if (renderer) {
                // Check if renderer has raycast target property
                // For now, assume all CanvasRenderer components are raycastable
                // Full implementation would check renderer->GetRaycastTarget()
                isRaycastable = true;
            }
            
            if (isRaycastable) {
                RaycastResult result;
                result.gameObject = obj;
                result.worldPosition = canvasPos;
                result.distance = 0.0;  // For UI, distance is not meaningful
                results.push_back(result);
            }
        }
        
        // Continue to children
        for (size_t i = 0; i < obj->GetChildCount(); ++i) {
            traverseHierarchy(obj->GetChild(i));
        }
    };
    
    // Start traversal from canvas root
    traverseHierarchy(gameObject);
    
    // Sort results by depth (deeper elements first, so topmost is last)
    // In Unity, elements rendered later are on top
    std::sort(results.begin(), results.end(),
        [](const RaycastResult& a, const RaycastResult& b) {
            // Sort by sibling index and depth in hierarchy
            // For now, just reverse order (last added is topmost)
            return false;  // Keep insertion order
        }
    );
    
    // Reverse so topmost element is first
    std::reverse(results.begin(), results.end());
    
    return static_cast<int>(results.size());
}

} // namespace UI
} // namespace Systems
} // namespace Engine
