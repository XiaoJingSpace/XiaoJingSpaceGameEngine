#pragma once

#include "../../Core/Math/Vector3d.h"
#include <vector>
#include <functional>

namespace Engine {
namespace Core {
    class GameObject;
}

namespace Systems {
namespace Physics {

/**
 * @brief Physics Query Result
 */
struct RaycastHit {
    Core::GameObject* gameObject = nullptr;
    Math::Vector3d point;
    Math::Vector3d normal;
    double distance = 0.0;
};

/**
 * @brief Physics Queries
 * 
 * Unity-style physics query functions
 */
class PhysicsQueries {
public:
    /**
     * @brief Raycast
     */
    static bool Raycast(const Math::Vector3d& origin, 
                        const Math::Vector3d& direction,
                        RaycastHit& hit,
                        double maxDistance = 1000.0);
    
    /**
     * @brief Raycast all
     */
    static std::vector<RaycastHit> RaycastAll(const Math::Vector3d& origin,
                                               const Math::Vector3d& direction,
                                               double maxDistance = 1000.0);
    
    /**
     * @brief Overlap sphere
     */
    static std::vector<Core::GameObject*> OverlapSphere(const Math::Vector3d& position,
                                                          double radius);
    
    /**
     * @brief Overlap box
     */
    static std::vector<Core::GameObject*> OverlapBox(const Math::Vector3d& center,
                                                      const Math::Vector3d& halfExtents);
    
    /**
     * @brief Check sphere
     */
    static bool CheckSphere(const Math::Vector3d& position, double radius);
    
    /**
     * @brief Check box
     */
    static bool CheckBox(const Math::Vector3d& center, const Math::Vector3d& halfExtents);
};

} // namespace Physics
} // namespace Systems
} // namespace Engine
