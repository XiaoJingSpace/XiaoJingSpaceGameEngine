// CRITICAL: Include precompiled header FIRST for MSVC
#ifdef _MSC_VER
#include "pch.h"
#endif

// CRITICAL: Include ALL standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <random>

// Include Engine headers AFTER standard library
#include "GUID.h"

namespace Engine {
namespace Utils {

// Define static members with full type information
::std::random_device GUID::s_randomDevice;
::std::mt19937 GUID::s_randomGenerator(s_randomDevice());
::std::uniform_int_distribution<uint32_t> GUID::s_distribution;

GUID::GUID() {
    m_data[0] = 0;
    m_data[1] = 0;
    m_data[2] = 0;
    m_data[3] = 0;
}

GUID::GUID(const ::std::string& guidString) {
    // Parse GUID string format: "550e8400-e29b-41d4-a716-446655440000"
    if (guidString.length() == 36) {
        ::std::stringstream ss;
        ss << ::std::hex << guidString.substr(0, 8);
        ss >> m_data[0];
        ss.clear();
        ss << ::std::hex << guidString.substr(9, 4) << guidString.substr(14, 4);
        ss >> m_data[1];
        ss.clear();
        ss << ::std::hex << guidString.substr(19, 4) << guidString.substr(24, 4);
        ss >> m_data[2];
        ss.clear();
        ss << ::std::hex << guidString.substr(28, 8);
        ss >> m_data[3];
    } else {
        m_data[0] = m_data[1] = m_data[2] = m_data[3] = 0;
    }
}

GUID GUID::Generate() {
    GUID guid;
    guid.m_data[0] = s_distribution(s_randomGenerator);
    guid.m_data[1] = s_distribution(s_randomGenerator);
    guid.m_data[2] = s_distribution(s_randomGenerator);
    guid.m_data[3] = s_distribution(s_randomGenerator);
    
    // Set version (4) and variant bits according to RFC 4122
    guid.m_data[1] = (guid.m_data[1] & 0xFFFF0FFF) | 0x00004000; // Version 4
    guid.m_data[2] = (guid.m_data[2] & 0x3FFFFFFF) | 0x80000000; // Variant 10
    
    return guid;
}

GUID GUID::FromString(const ::std::string& guidString) {
    return GUID(guidString);
}

::std::string GUID::ToString() const {
    ::std::stringstream ss;
    ss << ::std::hex << ::std::setfill('0') << ::std::setw(8) << m_data[0] << "-";
    ss << ::std::setw(4) << ((m_data[1] >> 16) & 0xFFFF) << "-";
    ss << ::std::setw(4) << (m_data[1] & 0xFFFF) << "-";
    ss << ::std::setw(4) << ((m_data[2] >> 16) & 0xFFFF) << "-";
    ss << ::std::setw(4) << (m_data[2] & 0xFFFF);
    ss << ::std::setw(8) << m_data[3];
    return ss.str();
}

bool GUID::IsValid() const {
    return m_data[0] != 0 || m_data[1] != 0 || m_data[2] != 0 || m_data[3] != 0;
}

bool GUID::operator==(const GUID& other) const {
    return m_data[0] == other.m_data[0] &&
           m_data[1] == other.m_data[1] &&
           m_data[2] == other.m_data[2] &&
           m_data[3] == other.m_data[3];
}

bool GUID::operator!=(const GUID& other) const {
    return !(*this == other);
}

bool GUID::operator<(const GUID& other) const {
    if (m_data[0] != other.m_data[0]) return m_data[0] < other.m_data[0];
    if (m_data[1] != other.m_data[1]) return m_data[1] < other.m_data[1];
    if (m_data[2] != other.m_data[2]) return m_data[2] < other.m_data[2];
    return m_data[3] < other.m_data[3];
}

size_t GUID::GetHash() const {
    size_t hash = 0;
    hash ^= ::std::hash<uint32_t>{}(m_data[0]) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
    hash ^= ::std::hash<uint32_t>{}(m_data[1]) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
    hash ^= ::std::hash<uint32_t>{}(m_data[2]) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
    hash ^= ::std::hash<uint32_t>{}(m_data[3]) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
    return hash;
}

} // namespace Utils
} // namespace Engine
