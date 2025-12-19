#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <vector>
#include <fstream>
#include <stack>
#include <cstdint>

// Include Engine headers AFTER standard library
#include "Serializer.h"
#include "Deserializer.h"

namespace Engine {
namespace Serialization {

/**
 * @brief Binary Serializer implementation
 * 
 * Serializes data to compact binary format
 */
class BinarySerializer : public Serializer {
public:
    BinarySerializer();
    explicit BinarySerializer(const std::string& filePath);
    ~BinarySerializer() override;
    
    // Get serialized binary data
    const std::vector<uint8_t>& GetData() const { return m_data; }
    
    // Save to file
    bool SaveToFile(const std::string& filePath);
    
    // Clear serializer state
    void Clear();
    
    // Serializer interface
    void WriteString(const std::string& key, const std::string& value) override;
    void WriteInt(const std::string& key, int value) override;
    void WriteUInt(const std::string& key, uint32_t value) override;
    void WriteInt64(const std::string& key, int64_t value) override;
    void WriteUInt64(const std::string& key, uint64_t value) override;
    void WriteFloat(const std::string& key, float value) override;
    void WriteDouble(const std::string& key, double value) override;
    void WriteBool(const std::string& key, bool value) override;
    
    void WriteVector3d(const std::string& key, const Math::Vector3d& value) override;
    void WriteQuaterniond(const std::string& key, const Math::Quaterniond& value) override;
    void WriteMatrix4d(const std::string& key, const Math::Matrix4d& value) override;
    
    void BeginObject(const std::string& key) override;
    void EndObject() override;
    void BeginArray(const std::string& key) override;
    void EndArray() override;
    
    void WriteArrayElementString(const std::string& value) override;
    void WriteArrayElementInt(int value) override;
    void WriteArrayElementDouble(double value) override;
    void WriteArrayElementBool(bool value) override;
    
    void WriteStringValue(const std::string& value) override;
    void WriteIntValue(int value) override;
    void WriteDoubleValue(double value) override;
    void WriteBoolValue(bool value) override;

private:
    std::vector<uint8_t> m_data;
    std::stack<size_t> m_objectStack;  // Stack for object start positions
    std::stack<size_t> m_arrayStack;   // Stack for array start positions
    bool m_inArray = false;
    
    void WriteBytes(const void* data, size_t size);
    void WriteUInt32(uint32_t value);
    void WriteStringInternal(const std::string& str);
    size_t GetCurrentPosition() const { return m_data.size(); }
};

/**
 * @brief Binary Deserializer implementation
 */
class BinaryDeserializer : public Deserializer {
public:
    BinaryDeserializer();
    explicit BinaryDeserializer(const std::vector<uint8_t>& data);
    explicit BinaryDeserializer(const std::string& filePath);
    ~BinaryDeserializer() override;
    
    // Load from binary data
    bool LoadFromData(const std::vector<uint8_t>& data);
    
    // Load from file
    bool LoadFromFile(const std::string& filePath);
    
    // Deserializer interface
    bool ReadString(const std::string& key, std::string& value) override;
    bool ReadInt(const std::string& key, int& value) override;
    bool ReadUInt(const std::string& key, uint32_t& value) override;
    bool ReadInt64(const std::string& key, int64_t& value) override;
    bool ReadUInt64(const std::string& key, uint64_t& value) override;
    bool ReadFloat(const std::string& key, float& value) override;
    bool ReadDouble(const std::string& key, double& value) override;
    bool ReadBool(const std::string& key, bool& value) override;
    
    bool ReadVector3d(const std::string& key, Math::Vector3d& value) override;
    bool ReadQuaterniond(const std::string& key, Math::Quaterniond& value) override;
    bool ReadMatrix4d(const std::string& key, Math::Matrix4d& value) override;
    
    bool BeginObject(const std::string& key) override;
    void EndObject() override;
    bool BeginArray(const std::string& key) override;
    void EndArray() override;
    size_t GetArraySize() override;
    
    bool ReadArrayElementString(std::string& value) override;
    bool ReadArrayElementInt(int& value) override;
    bool ReadArrayElementDouble(double& value) override;
    bool ReadArrayElementBool(bool& value) override;
    
    bool ReadStringValue(std::string& value) override;
    bool ReadIntValue(int& value) override;
    bool ReadDoubleValue(double& value) override;
    bool ReadBoolValue(bool& value) override;
    
    bool HasKey(const std::string& key) override;

private:
    std::vector<uint8_t> m_data;
    size_t m_position = 0;
    std::stack<size_t> m_objectStack;
    std::stack<size_t> m_arrayStack;
    std::stack<size_t> m_arraySizes;
    size_t m_arrayIndex = 0;
    bool m_inArray = false;
    
    bool ReadBytes(void* data, size_t size);
    bool ReadStringInternal(std::string& str);
    bool CanRead(size_t bytes) const;
    void SkipBytes(size_t bytes);
};

} // namespace Serialization
} // namespace Engine
