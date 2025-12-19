#pragma once

#include "Types.h"

namespace Engine {
namespace ECS {

/**
 * @brief Base class for all ECS components
 * 
 * Components are pure data structures (POD preferred).
 * They should not contain logic, only data.
 */
struct Component {
    virtual ~Component() = default;
    
    // Component type ID
    virtual ComponentTypeId GetTypeId() const = 0;
};

} // namespace ECS
} // namespace Engine
