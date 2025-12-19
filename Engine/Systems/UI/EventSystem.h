#pragma once

#include "../../Core/Math/Vector2d.h"
#include <vector>
#include <memory>
#include <functional>

namespace Engine {
namespace Systems {
namespace UI {

// Forward declarations
class Canvas;
class RectTransform;

/**
 * @brief UI事件类型
 */
enum class UIEventType {
    PointerEnter,
    PointerExit,
    PointerDown,
    PointerUp,
    PointerClick,
    PointerDrag,
    PointerScroll,
    Select,
    Deselect,
    Submit,
    Cancel
};

/**
 * @brief UI事件数据
 */
struct UIEventData {
    UIEventType type;
    Math::Vector2d position;      // Screen position
    Math::Vector2d delta;         // Delta for drag/scroll
    int button;                    // Mouse button (0=left, 1=right, 2=middle)
    bool isPointerOverUI;          // Is pointer over any UI element
    void* selectedObject;          // Selected GameObject pointer
};

/**
 * @brief UI事件处理器接口
 */
class IUIEventHandler {
public:
    virtual ~IUIEventHandler() = default;
    virtual bool HandleEvent(const UIEventData& event) = 0;
};

/**
 * @brief EventSystem - UI事件系统
 * 
 * 类似于Unity的EventSystem，处理UI交互事件（点击、拖拽等）
 */
class EventSystem {
public:
    static EventSystem& GetInstance();
    
    /**
     * @brief 初始化事件系统
     */
    void Initialize();
    
    /**
     * @brief 更新事件系统（每帧调用）
     */
    void Update(double deltaTime);
    
    /**
     * @brief 注册Canvas
     */
    void RegisterCanvas(Canvas* canvas);
    
    /**
     * @brief 注销Canvas
     */
    void UnregisterCanvas(Canvas* canvas);
    
    /**
     * @brief 处理鼠标输入
     */
    void ProcessMouseInput(const Math::Vector2d& position, int button, bool pressed);
    
    /**
     * @brief 处理鼠标移动
     */
    void ProcessMouseMove(const Math::Vector2d& position);
    
    /**
     * @brief 处理鼠标滚轮
     */
    void ProcessMouseScroll(const Math::Vector2d& delta);
    
    /**
     * @brief 射线检测UI元素
     * @param screenPos Screen position
     * @return Hit GameObject pointer, or nullptr if no hit
     */
    void* RaycastUI(const Math::Vector2d& screenPos);
    
    /**
     * @brief 获取当前选中的UI元素
     */
    void* GetSelectedObject() const { return selectedObject_; }
    
    /**
     * @brief 设置选中的UI元素
     */
    void SetSelectedObject(void* obj);
    
    /**
     * @brief 注册事件处理器
     */
    void RegisterHandler(IUIEventHandler* handler);
    
    /**
     * @brief 注销事件处理器
     */
    void UnregisterHandler(IUIEventHandler* handler);

private:
    EventSystem() = default;
    ~EventSystem() = default;
    EventSystem(const EventSystem&) = delete;
    EventSystem& operator=(const EventSystem&) = delete;
    
    std::vector<Canvas*> canvases_;
    std::vector<IUIEventHandler*> handlers_;
    
    void* selectedObject_ = nullptr;
    void* hoveredObject_ = nullptr;
    
    Math::Vector2d lastMousePosition_ = Math::Vector2d::zero;
    bool mouseButtonDown_[3] = {false, false, false};
    
    // Process events for a specific object
    void ProcessEventsForObject(void* obj, const UIEventData& event);
    
    // Sort canvases by sorting order
    void SortCanvases();
};

} // namespace UI
} // namespace Systems
} // namespace Engine
