#pragma once

// This file must be included AFTER namespace Engine closes
// to ensure std::hash specialization is in global namespace
// DO NOT include this file inside Engine namespace!

// Include standard library headers BEFORE any Engine headers
#include <cstddef>
#include <functional>

// Include Engine headers AFTER standard library
#include "GUID.h"

// Hash specialization for std::unordered_map
// Must be in global namespace, not Engine namespace
// We explicitly use ::std to ensure we're referencing the global std namespace
template<>
struct ::std::hash<::Engine::Utils::GUID> {
    ::std::size_t operator()(const ::Engine::Utils::GUID& guid) const {
        return guid.GetHash();
    }
};
