#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <cstdint>
// Note: <random>, <sstream>, <iomanip> are only included in .cpp file

namespace Engine {
namespace Utils {

/**
 * @brief Globally Unique Identifier
 * 
 * Generates and manages GUIDs for object identification.
 * Format: 8-4-4-4-12 hexadecimal digits (e.g., "550e8400-e29b-41d4-a716-446655440000")
 */
class GUID {
public:
    GUID();
    GUID(const ::std::string& guidString);
    
    // Generate new GUID
    static GUID Generate();
    
    // Create from string
    static GUID FromString(const ::std::string& guidString);
    
    // Convert to string
    ::std::string ToString() const;
    
    // Check if valid
    bool IsValid() const;
    
    // Comparison operators
    bool operator==(const GUID& other) const;
    bool operator!=(const GUID& other) const;
    bool operator<(const GUID& other) const;
    
    // Hash support
    size_t GetHash() const;

private:
    uint32_t m_data[4]; // 128 bits = 4 * 32 bits
    
    static ::std::random_device s_randomDevice;
    static ::std::mt19937 s_randomGenerator;
    static ::std::uniform_int_distribution<uint32_t> s_distribution;
};

} // namespace Utils
} // namespace Engine

// Hash specialization for std::unordered_map
// Must be in global namespace, not Engine namespace
// This specialization is defined after the Engine namespace closes
// to ensure it's in the global namespace
