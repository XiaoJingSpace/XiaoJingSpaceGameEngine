#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <vector>
#include <stack>

// Include Engine headers AFTER standard library
#include "Serializer.h"
#include "Deserializer.h"
#include "JSONValue.h"

// Forward declaration - will use nlohmann/json if available
// For now, use a simple implementation
namespace nlohmann {
    class json;
}

namespace Engine {
namespace Serialization {

/**
 * @brief JSON Serializer implementation
 * 
 * Serializes data to JSON format using nlohmann/json library
 */
class JSONSerializer : public Serializer {
public:
    JSONSerializer();
    ~JSONSerializer() override;
    
    // Get serialized JSON string
    ::std::string GetJSONString() const;
    
    // Clear serializer state
    void Clear();
    
    // Serializer interface
    void WriteString(const ::std::string& key, const ::std::string& value) override;
    void WriteInt(const ::std::string& key, int value) override;
    void WriteUInt(const ::std::string& key, uint32_t value) override;
    void WriteInt64(const ::std::string& key, int64_t value) override;
    void WriteUInt64(const ::std::string& key, uint64_t value) override;
    void WriteFloat(const ::std::string& key, float value) override;
    void WriteDouble(const ::std::string& key, double value) override;
    void WriteBool(const ::std::string& key, bool value) override;
    
    void WriteVector3d(const ::std::string& key, const Math::Vector3d& value) override;
    void WriteQuaterniond(const ::std::string& key, const Math::Quaterniond& value) override;
    void WriteMatrix4d(const ::std::string& key, const Math::Matrix4d& value) override;
    
    void BeginObject(const ::std::string& key) override;
    void EndObject() override;
    void BeginArray(const ::std::string& key) override;
    void EndArray() override;
    
    void WriteArrayElementString(const ::std::string& value) override;
    void WriteArrayElementInt(int value) override;
    void WriteArrayElementDouble(double value) override;
    void WriteArrayElementBool(bool value) override;
    
    void WriteStringValue(const ::std::string& value) override;
    void WriteIntValue(int value) override;
    void WriteDoubleValue(double value) override;
    void WriteBoolValue(bool value) override;

private:
    void* m_rootJson;  // nlohmann::json* (void* to avoid header dependency)
    ::std::stack<void*> m_jsonStack;  // Stack for nested objects/arrays
    
    void* GetCurrentJson();
    void PushJson(void* json);
    void PopJson();
};

/**
 * @brief JSON Deserializer implementation
 */
class JSONDeserializer : public Deserializer {
public:
    JSONDeserializer();
    explicit JSONDeserializer(const ::std::string& jsonString);
    ~JSONDeserializer() override;
    
    // Load from JSON string
    bool LoadFromString(const ::std::string& jsonString);
    
    // Deserializer interface
    bool ReadString(const ::std::string& key, ::std::string& value) override;
    bool ReadInt(const ::std::string& key, int& value) override;
    bool ReadUInt(const ::std::string& key, uint32_t& value) override;
    bool ReadInt64(const ::std::string& key, int64_t& value) override;
    bool ReadUInt64(const ::std::string& key, uint64_t& value) override;
    bool ReadFloat(const ::std::string& key, float& value) override;
    bool ReadDouble(const ::std::string& key, double& value) override;
    bool ReadBool(const ::std::string& key, bool& value) override;
    
    bool ReadVector3d(const ::std::string& key, Math::Vector3d& value) override;
    bool ReadQuaterniond(const ::std::string& key, Math::Quaterniond& value) override;
    bool ReadMatrix4d(const ::std::string& key, Math::Matrix4d& value) override;
    
    bool BeginObject(const ::std::string& key) override;
    void EndObject() override;
    bool BeginArray(const ::std::string& key) override;
    void EndArray() override;
    size_t GetArraySize() override;
    
    bool ReadArrayElementString(::std::string& value) override;
    bool ReadArrayElementInt(int& value) override;
    bool ReadArrayElementDouble(double& value) override;
    bool ReadArrayElementBool(bool& value) override;
    
    bool ReadStringValue(::std::string& value) override;
    bool ReadIntValue(int& value) override;
    bool ReadDoubleValue(double& value) override;
    bool ReadBoolValue(bool& value) override;
    
    bool HasKey(const ::std::string& key) override;

private:
    void* m_rootJson;  // nlohmann::json* (void* to avoid header dependency)
    ::std::stack<void*> m_jsonStack;  // Stack for nested objects/arrays
    size_t m_arrayIndex = 0;  // Current index in array
    
    void* GetCurrentJson() const;
    void PushJson(void* json);
    void PopJson();
};

} // namespace Serialization
} // namespace Engine
