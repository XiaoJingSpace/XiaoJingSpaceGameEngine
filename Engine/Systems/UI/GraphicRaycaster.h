#pragma once

#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector2d.h"
#include <vector>

namespace Engine {
namespace Systems {
namespace UI {

/**
 * @brief GraphicRaycaster - UI图形射线检测器
 * 
 * 类似于Unity的GraphicRaycaster，用于检测鼠标/触摸是否击中UI元素
 */
class GraphicRaycaster : public Core::Component {
public:
    GraphicRaycaster();
    ~GraphicRaycaster() override;
    
    // Component interface
    ECS::ComponentTypeId GetTypeId() const override;
    void OnCreate() override;
    void OnDestroy() override;
    
    /**
     * @brief 射线检测结果
     */
    struct RaycastResult {
        void* gameObject;           // Hit GameObject pointer
        Math::Vector2d worldPosition; // Hit position in world space
        double distance;            // Distance from ray origin
    };
    
    /**
     * @brief 执行射线检测
     * @param screenPos Screen position
     * @param results Output results
     * @return Number of hits
     */
    int Raycast(const Math::Vector2d& screenPos, std::vector<RaycastResult>& results);
    
    /**
     * @brief 是否阻塞射线（如果为false，射线会穿透）
     */
    bool GetBlocking() const { return blocking_; }
    void SetBlocking(bool blocking) { blocking_ = blocking; }
    
    /**
     * @brief 是否忽略反转的图形（背面剔除）
     */
    bool GetIgnoreReversedGraphics() const { return ignoreReversedGraphics_; }
    void SetIgnoreReversedGraphics(bool ignore) { ignoreReversedGraphics_ = ignore; }

private:
    bool blocking_ = true;
    bool ignoreReversedGraphics_ = true;
};

} // namespace UI
} // namespace Systems
} // namespace Engine
