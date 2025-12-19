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
 * @brief Serializer base class
 * 
 * Provides interface for serializing data to various formats (JSON, Binary, etc.)
 */
class Serializer {
public:
    virtual ~Serializer() = default;
    
    // Basic types
    virtual void WriteString(const ::std::string& key, const ::std::string& value) = 0;
    virtual void WriteInt(const ::std::string& key, int value) = 0;
    virtual void WriteUInt(const ::std::string& key, uint32_t value) = 0;
    virtual void WriteInt64(const ::std::string& key, int64_t value) = 0;
    virtual void WriteUInt64(const ::std::string& key, uint64_t value) = 0;
    virtual void WriteFloat(const ::std::string& key, float value) = 0;
    virtual void WriteDouble(const ::std::string& key, double value) = 0;
    virtual void WriteBool(const ::std::string& key, bool value) = 0;
    
    // Math types (double precision)
    virtual void WriteVector3d(const ::std::string& key, const Math::Vector3d& value) = 0;
    virtual void WriteQuaterniond(const ::std::string& key, const Math::Quaterniond& value) = 0;
    virtual void WriteMatrix4d(const ::std::string& key, const Math::Matrix4d& value) = 0;
    
    // Complex types
    virtual void BeginObject(const ::std::string& key) = 0;
    virtual void EndObject() = 0;
    virtual void BeginArray(const ::std::string& key) = 0;
    virtual void EndArray() = 0;
    
    // Array element writing (for arrays)
    virtual void WriteArrayElementString(const ::std::string& value) = 0;
    virtual void WriteArrayElementInt(int value) = 0;
    virtual void WriteArrayElementDouble(double value) = 0;
    virtual void WriteArrayElementBool(bool value) = 0;
    
    // Helper methods for writing without key (for array elements)
    virtual void WriteStringValue(const ::std::string& value) = 0;
    virtual void WriteIntValue(int value) = 0;
    virtual void WriteDoubleValue(double value) = 0;
    virtual void WriteBoolValue(bool value) = 0;
};

} // namespace Serialization
} // namespace Engine
