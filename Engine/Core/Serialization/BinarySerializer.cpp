// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <cstring>
#include <algorithm>
#include <fstream>

// Include Engine headers AFTER standard library
#include "BinarySerializer.h"

namespace Engine {
namespace Serialization {

// Binary format version
static const uint32_t BINARY_FORMAT_VERSION = 1;

enum class Marker : uint8_t {
    ObjectStart = 0x01,
    ObjectEnd = 0x02,
    ArrayStart = 0x03,
    ArrayEnd = 0x04,
    String = 0x10,
    Int32 = 0x20,
    UInt32 = 0x21,
    Int64 = 0x22,
    UInt64 = 0x23,
    Float = 0x30,
    Double = 0x31,
    Bool = 0x40
};

BinarySerializer::BinarySerializer() {
    // Write format version
    WriteUInt32(BINARY_FORMAT_VERSION);
}

BinarySerializer::BinarySerializer(const std::string& filePath) {
    WriteUInt32(BINARY_FORMAT_VERSION);
    // File will be written in SaveToFile()
}

BinarySerializer::~BinarySerializer() {
}

bool BinarySerializer::SaveToFile(const std::string& filePath) {
    std::ofstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.write(reinterpret_cast<const char*>(m_data.data()), m_data.size());
    file.close();
    return true;
}

void BinarySerializer::Clear() {
    m_data.clear();
    while (!m_objectStack.empty()) m_objectStack.pop();
    while (!m_arrayStack.empty()) m_arrayStack.pop();
    m_inArray = false;
    WriteUInt32(BINARY_FORMAT_VERSION);
}

void BinarySerializer::WriteBytes(const void* data, size_t size) {
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    m_data.insert(m_data.end(), bytes, bytes + size);
}

void BinarySerializer::WriteStringInternal(const std::string& str) {
    uint32_t length = static_cast<uint32_t>(str.length());
    WriteUInt32(length);
    WriteBytes(str.data(), length);
}

void BinarySerializer::WriteUInt32(uint32_t value) {
    WriteBytes(&value, sizeof(uint32_t));
}

void BinarySerializer::WriteString(const std::string& key, const std::string& value) {
    if (!m_inArray) {
        WriteStringInternal(key);  // Write key
    }
    Marker m = Marker::String;
    WriteBytes(&m, sizeof(Marker));
    WriteStringInternal(value);
}

void BinarySerializer::WriteInt(const std::string& key, int value) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::Int32;
    WriteBytes(&m, sizeof(Marker));
    WriteBytes(&value, sizeof(int32_t));
}

void BinarySerializer::WriteUInt(const std::string& key, uint32_t value) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::UInt32;
    WriteBytes(&m, sizeof(Marker));
    WriteBytes(&value, sizeof(uint32_t));
}

void BinarySerializer::WriteInt64(const std::string& key, int64_t value) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::Int64;
    WriteBytes(&m, sizeof(Marker));
    WriteBytes(&value, sizeof(int64_t));
}

void BinarySerializer::WriteUInt64(const std::string& key, uint64_t value) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::UInt64;
    WriteBytes(&m, sizeof(Marker));
    WriteBytes(&value, sizeof(uint64_t));
}

void BinarySerializer::WriteFloat(const std::string& key, float value) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::Float;
    WriteBytes(&m, sizeof(Marker));
    WriteBytes(&value, sizeof(float));
}

void BinarySerializer::WriteDouble(const std::string& key, double value) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::Double;
    WriteBytes(&m, sizeof(Marker));
    WriteBytes(&value, sizeof(double));
}

void BinarySerializer::WriteBool(const std::string& key, bool value) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::Bool;
    WriteBytes(&m, sizeof(Marker));
    uint8_t b = value ? 1 : 0;
    WriteBytes(&b, sizeof(uint8_t));
}

void BinarySerializer::WriteVector3d(const std::string& key, const Math::Vector3d& value) {
    BeginObject(key);
    WriteDouble("x", value.x);
    WriteDouble("y", value.y);
    WriteDouble("z", value.z);
    EndObject();
}

void BinarySerializer::WriteQuaterniond(const std::string& key, const Math::Quaterniond& value) {
    BeginObject(key);
    WriteDouble("x", value.x);
    WriteDouble("y", value.y);
    WriteDouble("z", value.z);
    WriteDouble("w", value.w);
    EndObject();
}

void BinarySerializer::WriteMatrix4d(const std::string& key, const Math::Matrix4d& value) {
    BeginArray(key);
    for (int i = 0; i < 16; ++i) {
        WriteArrayElementDouble(value.m[i]);
    }
    EndArray();
}

void BinarySerializer::BeginObject(const std::string& key) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::ObjectStart;
    WriteBytes(&m, sizeof(Marker));
    m_objectStack.push(GetCurrentPosition());
}

void BinarySerializer::EndObject() {
    Marker m = Marker::ObjectEnd;
    WriteBytes(&m, sizeof(Marker));
    if (!m_objectStack.empty()) {
        m_objectStack.pop();
    }
}

void BinarySerializer::BeginArray(const std::string& key) {
    if (!m_inArray) {
        WriteStringInternal(key);
    }
    Marker m = Marker::ArrayStart;
    WriteBytes(&m, sizeof(Marker));
    size_t arrayStart = GetCurrentPosition();
    WriteUInt32(0);  // Placeholder for array size
    m_arrayStack.push(arrayStart);
    m_inArray = true;
}

void BinarySerializer::EndArray() {
    size_t arrayEnd = GetCurrentPosition();
    if (!m_arrayStack.empty()) {
        size_t arrayStart = m_arrayStack.top();
        m_arrayStack.pop();
        
        // Calculate array size (excluding size field itself)
        uint32_t arraySize = static_cast<uint32_t>((arrayEnd - arrayStart - sizeof(uint32_t)) / sizeof(uint32_t)); // Approximate
        // TODO: Track actual element count
        
        // Write size at array start position
        *reinterpret_cast<uint32_t*>(&m_data[arrayStart]) = arraySize;
    }
    Marker m = Marker::ArrayEnd;
    WriteBytes(&m, sizeof(Marker));
    m_inArray = false;
}

void BinarySerializer::WriteArrayElementString(const std::string& value) {
    Marker m = Marker::String;
    WriteBytes(&m, sizeof(Marker));
    WriteStringInternal(value);
}

void BinarySerializer::WriteArrayElementInt(int value) {
    Marker m = Marker::Int32;
    WriteBytes(&m, sizeof(Marker));
    WriteBytes(&value, sizeof(int32_t));
}

void BinarySerializer::WriteArrayElementDouble(double value) {
    Marker m = Marker::Double;
    WriteBytes(&m, sizeof(Marker));
    WriteBytes(&value, sizeof(double));
}

void BinarySerializer::WriteArrayElementBool(bool value) {
    Marker m = Marker::Bool;
    WriteBytes(&m, sizeof(Marker));
    uint8_t b = value ? 1 : 0;
    WriteBytes(&b, sizeof(uint8_t));
}

void BinarySerializer::WriteStringValue(const std::string& value) {
    WriteArrayElementString(value);
}

void BinarySerializer::WriteIntValue(int value) {
    WriteArrayElementInt(value);
}

void BinarySerializer::WriteDoubleValue(double value) {
    WriteArrayElementDouble(value);
}

void BinarySerializer::WriteBoolValue(bool value) {
    WriteArrayElementBool(value);
}

// BinaryDeserializer implementation
BinaryDeserializer::BinaryDeserializer() : m_position(0), m_arrayIndex(0), m_inArray(false) {
}

BinaryDeserializer::BinaryDeserializer(const std::vector<uint8_t>& data) 
    : m_data(data), m_position(0), m_arrayIndex(0), m_inArray(false) {
    if (m_data.size() >= sizeof(uint32_t)) {
        uint32_t version;
        ReadBytes(&version, sizeof(uint32_t));
        // Version check can be added here
    }
}

BinaryDeserializer::BinaryDeserializer(const std::string& filePath) 
    : m_position(0), m_arrayIndex(0), m_inArray(false) {
    LoadFromFile(filePath);
}

BinaryDeserializer::~BinaryDeserializer() {
}

bool BinaryDeserializer::LoadFromData(const std::vector<uint8_t>& data) {
    m_data = data;
    m_position = 0;
    m_arrayIndex = 0;
    m_inArray = false;
    
    if (m_data.size() >= sizeof(uint32_t)) {
        uint32_t version;
        if (!ReadBytes(&version, sizeof(uint32_t))) {
            return false;
        }
        // Version check
    }
    return true;
}

bool BinaryDeserializer::LoadFromFile(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return false;
    }
    
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    m_data.resize(fileSize);
    file.read(reinterpret_cast<char*>(m_data.data()), fileSize);
    file.close();
    
    m_position = 0;
    m_arrayIndex = 0;
    m_inArray = false;
    
    if (m_data.size() >= sizeof(uint32_t)) {
        uint32_t version;
        if (!ReadBytes(&version, sizeof(uint32_t))) {
            return false;
        }
    }
    
    return true;
}

bool BinaryDeserializer::ReadBytes(void* data, size_t size) {
    if (!CanRead(size)) {
        return false;
    }
    std::memcpy(data, &m_data[m_position], size);
    m_position += size;
    return true;
}

bool BinaryDeserializer::ReadStringInternal(std::string& str) {
    uint32_t length;
    if (!ReadBytes(&length, sizeof(uint32_t))) {
        return false;
    }
    
    if (!CanRead(length)) {
        return false;
    }
    
    str.assign(reinterpret_cast<const char*>(&m_data[m_position]), length);
    m_position += length;
    return true;
}

bool BinaryDeserializer::CanRead(size_t bytes) const {
    return (m_position + bytes) <= m_data.size();
}

void BinaryDeserializer::SkipBytes(size_t bytes) {
    m_position += bytes;
}

bool BinaryDeserializer::ReadString(const std::string& key, std::string& value) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::String) {
        return false;
    }
    
    return ReadStringInternal(value);
}

bool BinaryDeserializer::ReadInt(const std::string& key, int& value) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::Int32) {
        return false;
    }
    
    int32_t v;
    if (!ReadBytes(&v, sizeof(int32_t))) {
        return false;
    }
    value = static_cast<int>(v);
    return true;
}

bool BinaryDeserializer::ReadUInt(const std::string& key, uint32_t& value) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::UInt32) {
        return false;
    }
    
    return ReadBytes(&value, sizeof(uint32_t));
}

bool BinaryDeserializer::ReadInt64(const std::string& key, int64_t& value) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::Int64) {
        return false;
    }
    
    return ReadBytes(&value, sizeof(int64_t));
}

bool BinaryDeserializer::ReadUInt64(const std::string& key, uint64_t& value) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::UInt64) {
        return false;
    }
    
    return ReadBytes(&value, sizeof(uint64_t));
}

bool BinaryDeserializer::ReadFloat(const std::string& key, float& value) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::Float) {
        return false;
    }
    
    return ReadBytes(&value, sizeof(float));
}

bool BinaryDeserializer::ReadDouble(const std::string& key, double& value) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::Double) {
        return false;
    }
    
    return ReadBytes(&value, sizeof(double));
}

bool BinaryDeserializer::ReadBool(const std::string& key, bool& value) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::Bool) {
        return false;
    }
    
    uint8_t b;
    if (!ReadBytes(&b, sizeof(uint8_t))) {
        return false;
    }
    value = (b != 0);
    return true;
}

bool BinaryDeserializer::ReadVector3d(const std::string& key, Math::Vector3d& value) {
    if (!BeginObject(key)) return false;
    
    double x = 0.0, y = 0.0, z = 0.0;
    bool success = ReadDouble("x", x) && ReadDouble("y", y) && ReadDouble("z", z);
    
    EndObject();
    
    if (success) {
        value.x = x;
        value.y = y;
        value.z = z;
    }
    return success;
}

bool BinaryDeserializer::ReadQuaterniond(const std::string& key, Math::Quaterniond& value) {
    if (!BeginObject(key)) return false;
    
    double x = 0.0, y = 0.0, z = 0.0, w = 1.0;
    bool success = ReadDouble("x", x) && ReadDouble("y", y) && 
                   ReadDouble("z", z) && ReadDouble("w", w);
    
    EndObject();
    
    if (success) {
        value.x = x;
        value.y = y;
        value.z = z;
        value.w = w;
    }
    return success;
}

bool BinaryDeserializer::ReadMatrix4d(const std::string& key, Math::Matrix4d& value) {
    if (!BeginArray(key)) return false;
    
    bool success = true;
    for (int i = 0; i < 16; ++i) {
        double d;
        if (!ReadArrayElementDouble(d)) {
            success = false;
            break;
        }
        value.m[i] = d;
    }
    
    EndArray();
    return success;
}

bool BinaryDeserializer::BeginObject(const std::string& key) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::ObjectStart) {
        return false;
    }
    
    m_objectStack.push(m_position);
    return true;
}

void BinaryDeserializer::EndObject() {
    Marker marker;
    ReadBytes(&marker, sizeof(Marker));  // Read ObjectEnd marker
    if (!m_objectStack.empty()) {
        m_objectStack.pop();
    }
}

bool BinaryDeserializer::BeginArray(const std::string& key) {
    if (!m_inArray) {
        std::string readKey;
        if (!ReadStringInternal(readKey) || readKey != key) {
            return false;
        }
    }
    
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::ArrayStart) {
        return false;
    }
    
    uint32_t arraySize;
    if (!ReadBytes(&arraySize, sizeof(uint32_t))) {
        return false;
    }
    
    m_arrayStack.push(m_position);
    m_arraySizes.push(arraySize);
    m_arrayIndex = 0;
    m_inArray = true;
    return true;
}

void BinaryDeserializer::EndArray() {
    Marker marker;
    ReadBytes(&marker, sizeof(Marker));  // Read ArrayEnd marker
    if (!m_arrayStack.empty()) {
        m_arrayStack.pop();
    }
    if (!m_arraySizes.empty()) {
        m_arraySizes.pop();
    }
    m_arrayIndex = 0;
    m_inArray = false;
}

size_t BinaryDeserializer::GetArraySize() {
    if (m_arraySizes.empty()) return 0;
    return m_arraySizes.top();
}

bool BinaryDeserializer::ReadArrayElementString(std::string& value) {
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::String) {
        return false;
    }
    return ReadStringInternal(value);
}

bool BinaryDeserializer::ReadArrayElementInt(int& value) {
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::Int32) {
        return false;
    }
    int32_t v;
    if (!ReadBytes(&v, sizeof(int32_t))) {
        return false;
    }
    value = static_cast<int>(v);
    return true;
}

bool BinaryDeserializer::ReadArrayElementDouble(double& value) {
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::Double) {
        return false;
    }
    return ReadBytes(&value, sizeof(double));
}

bool BinaryDeserializer::ReadArrayElementBool(bool& value) {
    Marker marker;
    if (!ReadBytes(&marker, sizeof(Marker)) || marker != Marker::Bool) {
        return false;
    }
    uint8_t b;
    if (!ReadBytes(&b, sizeof(uint8_t))) {
        return false;
    }
    value = (b != 0);
    return true;
}

bool BinaryDeserializer::ReadStringValue(std::string& value) {
    return ReadArrayElementString(value);
}

bool BinaryDeserializer::ReadIntValue(int& value) {
    return ReadArrayElementInt(value);
}

bool BinaryDeserializer::ReadDoubleValue(double& value) {
    return ReadArrayElementDouble(value);
}

bool BinaryDeserializer::ReadBoolValue(bool& value) {
    return ReadArrayElementBool(value);
}

bool BinaryDeserializer::HasKey(const std::string& key) {
    // For binary format, we need to scan ahead
    // This is a simplified implementation
    size_t savedPos = m_position;
    std::string readKey;
    bool hasKey = ReadStringInternal(readKey) && readKey == key;
    m_position = savedPos;
    return hasKey;
}

} // namespace Serialization
} // namespace Engine
