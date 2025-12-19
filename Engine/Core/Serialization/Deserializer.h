#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>

// Include Engine headers AFTER standard library
#include "../Math/Vector3d.h"
#include "../Math/Quaterniond.h"
#include "../Math/Matrix4d.h"

namespace Engine {
namespace Serialization {

/**
 * @brief Deserializer base class
 * 
 * Provides interface for deserializing data from various formats
 */
class Deserializer {
public:
    virtual ~Deserializer() = default;
    
    // Basic types
    virtual bool ReadString(const ::std::string& key, ::std::string& value) = 0;
    virtual bool ReadInt(const ::std::string& key, int& value) = 0;
    virtual bool ReadUInt(const ::std::string& key, uint32_t& value) = 0;
    virtual bool ReadInt64(const ::std::string& key, int64_t& value) = 0;
    virtual bool ReadUInt64(const ::std::string& key, uint64_t& value) = 0;
    virtual bool ReadFloat(const ::std::string& key, float& value) = 0;
    virtual bool ReadDouble(const ::std::string& key, double& value) = 0;
    virtual bool ReadBool(const ::std::string& key, bool& value) = 0;
    
    // Math types (double precision)
    virtual bool ReadVector3d(const ::std::string& key, Math::Vector3d& value) = 0;
    virtual bool ReadQuaterniond(const ::std::string& key, Math::Quaterniond& value) = 0;
    virtual bool ReadMatrix4d(const ::std::string& key, Math::Matrix4d& value) = 0;
    
    // Complex types
    virtual bool BeginObject(const ::std::string& key) = 0;
    virtual void EndObject() = 0;
    virtual bool BeginArray(const ::std::string& key) = 0;
    virtual void EndArray() = 0;
    virtual size_t GetArraySize() = 0;
    
    // Array element reading
    virtual bool ReadArrayElementString(::std::string& value) = 0;
    virtual bool ReadArrayElementInt(int& value) = 0;
    virtual bool ReadArrayElementDouble(double& value) = 0;
    virtual bool ReadArrayElementBool(bool& value) = 0;
    
    // Helper methods for reading without key (for array elements)
    virtual bool ReadStringValue(::std::string& value) = 0;
    virtual bool ReadIntValue(int& value) = 0;
    virtual bool ReadDoubleValue(double& value) = 0;
    virtual bool ReadBoolValue(bool& value) = 0;
    
    // Check if key exists
    virtual bool HasKey(const ::std::string& key) = 0;
};

} // namespace Serialization
} // namespace Engine
