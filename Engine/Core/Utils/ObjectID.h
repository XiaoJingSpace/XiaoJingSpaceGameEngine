#pragma once

#include <cstdint>
#include <atomic>

namespace Engine {
namespace Utils {

/**
 * @brief Object ID generator
 * 
 * Generates unique IDs for engine objects.
 * Thread-safe and efficient.
 */
class ObjectID {
public:
    using IDType = uint64_t;
    
    // Generate new unique ID
    static IDType Generate() {
        return s_nextID.fetch_add(1, std::memory_order_relaxed);
    }
    
    // Get current ID counter (for debugging)
    static IDType GetCurrentID() {
        return s_nextID.load(std::memory_order_acquire);
    }
    
    // Reset ID counter (use with caution, mainly for testing)
    static void Reset() {
        s_nextID.store(1, std::memory_order_release);
    }

private:
    static std::atomic<IDType> s_nextID;
};

} // namespace Utils
} // namespace Engine
