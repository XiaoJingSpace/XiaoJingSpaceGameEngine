#pragma once

#include <cstdint>
#include <bitset>
#include <type_traits>

namespace Engine {
namespace ECS {

// Entity ID type
using Entity = uint64_t;

// Component type ID
using ComponentTypeId = uint32_t;

// Component mask type (supports up to 64 component types)
using ComponentMask = std::bitset<64>;

// Invalid entity ID
constexpr Entity INVALID_ENTITY = 0;

// Component type ID counter
inline ComponentTypeId GetNextComponentTypeId() {
    static ComponentTypeId counter = 0;
    return counter++;
}

// Get component type ID for a type
template<typename T>
ComponentTypeId GetComponentTypeId() {
    static ComponentTypeId id = GetNextComponentTypeId();
    return id;
}

// Get component mask for a type
template<typename T>
ComponentMask GetComponentMask() {
    ComponentMask mask;
    mask.set(GetComponentTypeId<T>());
    return mask;
}

// Get component mask for multiple types
template<typename... Components>
ComponentMask GetComponentMask() {
    ComponentMask mask;
    ((mask.set(GetComponentTypeId<Components>())), ...);
    return mask;
}

} // namespace ECS
} // namespace Engine
