#include "EventSystem.h"
#include "Canvas.h"
#include "RectTransform.h"
#include "GraphicRaycaster.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Systems/Input/Input.h"
#include "../../Systems/Input/InputManager.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Systems {
namespace UI {

EventSystem& EventSystem::GetInstance() {
    static EventSystem instance;
    return instance;
}

void EventSystem::Initialize() {
    // Initialize event system
}

void EventSystem::Update(double deltaTime) {
    // Update mouse input
    Math::Vector2d mousePos(Input::GetMousePosition().x, Input::GetMousePosition().y);
    
    // Check for mouse button down/up
    for (int i = 0; i < 3; ++i) {
        bool currentState = Input::GetMouseButton(i);
        if (currentState != mouseButtonDown_[i]) {
            if (currentState) {
                ProcessMouseInput(mousePos, i, true);
            } else {
                ProcessMouseInput(mousePos, i, false);
            }
            mouseButtonDown_[i] = currentState;
        }
    }
    
    // Process mouse move
    if (mousePos.x != lastMousePosition_.x || mousePos.y != lastMousePosition_.y) {
        ProcessMouseMove(mousePos);
        lastMousePosition_ = mousePos;
    }
    
    // Process mouse scroll
    Math::Vector2d scrollDelta(Input::GetMouseScrollDelta().x, Input::GetMouseScrollDelta().y);
    if (std::abs(scrollDelta.x) > 0.001 || std::abs(scrollDelta.y) > 0.001) {
        ProcessMouseScroll(scrollDelta);
    }
}

void EventSystem::RegisterCanvas(Canvas* canvas) {
    if (canvas) {
        canvases_.push_back(canvas);
        SortCanvases();
    }
}

void EventSystem::UnregisterCanvas(Canvas* canvas) {
    canvases_.erase(
        std::remove(canvases_.begin(), canvases_.end(), canvas),
        canvases_.end()
    );
}

void EventSystem::ProcessMouseInput(const Math::Vector2d& position, int button, bool pressed) {
    void* hitObject = RaycastUI(position);
    
    UIEventData event;
    event.position = position;
    event.button = button;
    event.isPointerOverUI = (hitObject != nullptr);
    event.selectedObject = hitObject;
    
    if (pressed) {
        event.type = UIEventType::PointerDown;
        if (hitObject) {
            SetSelectedObject(hitObject);
        }
    } else {
        event.type = UIEventType::PointerUp;
        if (hitObject == selectedObject_) {
            // Click event
            UIEventData clickEvent = event;
            clickEvent.type = UIEventType::PointerClick;
            ProcessEventsForObject(hitObject, clickEvent);
        }
        SetSelectedObject(nullptr);
    }
    
    if (hitObject) {
        ProcessEventsForObject(hitObject, event);
    }
}

void EventSystem::ProcessMouseMove(const Math::Vector2d& position) {
    void* hitObject = RaycastUI(position);
    
    UIEventData event;
    event.position = position;
    event.isPointerOverUI = (hitObject != nullptr);
    event.selectedObject = hitObject;
    
    if (hitObject != hoveredObject_) {
        // Pointer exit old object
        if (hoveredObject_) {
            UIEventData exitEvent = event;
            exitEvent.type = UIEventType::PointerExit;
            ProcessEventsForObject(hoveredObject_, exitEvent);
        }
        
        // Pointer enter new object
        if (hitObject) {
            UIEventData enterEvent = event;
            enterEvent.type = UIEventType::PointerEnter;
            ProcessEventsForObject(hitObject, enterEvent);
        }
        
        hoveredObject_ = hitObject;
    }
    
    // Drag event
    if (selectedObject_ && (std::abs(position.x - lastMousePosition_.x) > 0.1 || 
                            std::abs(position.y - lastMousePosition_.y) > 0.1)) {
        UIEventData dragEvent = event;
        dragEvent.type = UIEventType::PointerDrag;
        dragEvent.delta = Math::Vector2d(
            position.x - lastMousePosition_.x,
            position.y - lastMousePosition_.y
        );
        ProcessEventsForObject(selectedObject_, dragEvent);
    }
}

void EventSystem::ProcessMouseScroll(const Math::Vector2d& delta) {
    void* hitObject = RaycastUI(lastMousePosition_);
    
    if (hitObject) {
        UIEventData event;
        event.type = UIEventType::PointerScroll;
        event.position = lastMousePosition_;
        event.delta = delta;
        event.isPointerOverUI = true;
        event.selectedObject = hitObject;
        
        ProcessEventsForObject(hitObject, event);
    }
}

void* EventSystem::RaycastUI(const Math::Vector2d& screenPos) {
    // Sort canvases by sorting order (highest first)
    SortCanvases();
    
    // Raycast from highest sorting order to lowest
    // Return first hit (topmost element)
    for (auto it = canvases_.rbegin(); it != canvases_.rend(); ++it) {
        Canvas* canvas = *it;
        if (!canvas) continue;
        
        auto* canvasGameObject = canvas->GetGameObject();
        if (!canvasGameObject) continue;
        
        // Get GraphicRaycaster from canvas
        GraphicRaycaster* raycaster = canvasGameObject->GetComponent<GraphicRaycaster>();
        if (!raycaster) continue;
        
        // Perform raycast
        std::vector<GraphicRaycaster::RaycastResult> results;
        int hitCount = raycaster->Raycast(screenPos, results);
        
        if (hitCount > 0 && !results.empty()) {
            // Return the first (topmost) hit
            return results[0].gameObject;
        }
        
        // If this canvas blocks raycasts, stop here
        if (raycaster->GetBlocking()) {
            break;
        }
    }
    
    return nullptr;
}

void EventSystem::SetSelectedObject(void* obj) {
    if (obj != selectedObject_) {
        // Deselect old object
        if (selectedObject_) {
            UIEventData event;
            event.type = UIEventType::Deselect;
            event.selectedObject = selectedObject_;
            ProcessEventsForObject(selectedObject_, event);
        }
        
        selectedObject_ = obj;
        
        // Select new object
        if (selectedObject_) {
            UIEventData event;
            event.type = UIEventType::Select;
            event.selectedObject = selectedObject_;
            ProcessEventsForObject(selectedObject_, event);
        }
    }
}

void EventSystem::RegisterHandler(IUIEventHandler* handler) {
    if (handler) {
        handlers_.push_back(handler);
    }
}

void EventSystem::UnregisterHandler(IUIEventHandler* handler) {
    handlers_.erase(
        std::remove(handlers_.begin(), handlers_.end(), handler),
        handlers_.end()
    );
}

void EventSystem::ProcessEventsForObject(void* obj, const UIEventData& event) {
    // Notify all handlers
    for (auto* handler : handlers_) {
        if (handler) {
            handler->HandleEvent(event);
        }
    }
}

void EventSystem::SortCanvases() {
    std::sort(canvases_.begin(), canvases_.end(), 
        [](Canvas* a, Canvas* b) {
            return a->GetSortingOrder() < b->GetSortingOrder();
        }
    );
}

} // namespace UI
} // namespace Systems
} // namespace Engine
