// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <sstream>
#include <iomanip>
#include <cstring>
#include <map>
#include <vector>

// Include Engine headers AFTER standard library
// CRITICAL: Include JSONValue.h BEFORE JSONSerializer.h to ensure types are defined
#include "JSONValue.h"
#include "JSONSerializer.h"
#include "JSONParser.h"
#include "../../Core/Log.h"

// Simple JSON implementation (can be replaced with nlohmann/json later)
namespace Engine {
namespace Serialization {

// Helper function to escape JSON string
::std::string EscapeJSONString(const ::std::string& str) {
    ::std::ostringstream oss;
    for (char c : str) {
        switch (c) {
            case '"': oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    oss << "\\u" << ::std::hex << ::std::setw(4) << ::std::setfill('0') 
                        << static_cast<int>(c);
                } else {
                    oss << c;
                }
                break;
        }
    }
    return oss.str();
}

// Helper function to serialize JSON value to string
::std::string SerializeJSONValue(const JSONValue& value, int indent = 0) {
    ::std::ostringstream oss;
    ::std::string indentStr(indent * 2, ' ');
    
    switch (value.type) {
        case JSONValueType::Null:
            oss << "null";
            break;
        case JSONValueType::String:
            oss << "\"" << EscapeJSONString(value.stringValue) << "\"";
            break;
        case JSONValueType::Number:
            oss << ::std::fixed << ::std::setprecision(15) << value.numberValue;
            break;
        case JSONValueType::Boolean:
            oss << (value.boolValue ? "true" : "false");
            break;
        case JSONValueType::Object:
            oss << "{\n";
            {
                bool first = true;
                for (const auto& pair : value.objectValues) {
                    if (!first) oss << ",\n";
                    first = false;
                    oss << indentStr << "  \"" << EscapeJSONString(pair.first) << "\": "
                        << SerializeJSONValue(pair.second, indent + 1);
                }
            }
            oss << "\n" << indentStr << "}";
            break;
        case JSONValueType::Array:
            oss << "[\n";
            {
                bool first = true;
                for (const auto& elem : value.arrayValues) {
                    if (!first) oss << ",\n";
                    first = false;
                    oss << indentStr << "  " << SerializeJSONValue(elem, indent + 1);
                }
            }
            oss << "\n" << indentStr << "]";
            break;
    }
    return oss.str();
}

JSONSerializer::JSONSerializer() {
    this->m_rootJson = new JSONValue();
    static_cast<JSONValue*>(this->m_rootJson)->type = JSONValueType::Object;
    this->m_jsonStack.push(this->m_rootJson);
}

JSONSerializer::~JSONSerializer() {
    while (!this->m_jsonStack.empty()) {
        this->m_jsonStack.pop();
    }
    if (this->m_rootJson) {
        delete static_cast<JSONValue*>(this->m_rootJson);
        this->m_rootJson = nullptr;
    }
}

::std::string JSONSerializer::GetJSONString() const {
    if (!this->m_rootJson) return "{}";
    return SerializeJSONValue(*static_cast<JSONValue*>(this->m_rootJson));
}

void JSONSerializer::Clear() {
    while (!this->m_jsonStack.empty()) {
        this->m_jsonStack.pop();
    }
    if (this->m_rootJson) {
        delete static_cast<JSONValue*>(this->m_rootJson);
    }
    this->m_rootJson = new JSONValue();
    static_cast<JSONValue*>(this->m_rootJson)->type = JSONValueType::Object;
    this->m_jsonStack.push(this->m_rootJson);
}

void* JSONSerializer::GetCurrentJson() {
    if (this->m_jsonStack.empty()) return nullptr;
    return this->m_jsonStack.top();
}

void JSONSerializer::PushJson(void* json) {
    this->m_jsonStack.push(json);
}

void JSONSerializer::PopJson() {
    if (!this->m_jsonStack.empty()) {
        this->m_jsonStack.pop();
    }
}

void JSONSerializer::WriteString(const ::std::string& key, const ::std::string& value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Object) {
        current->objectValues[key] = JSONValue(value);
    }
}

void JSONSerializer::WriteDouble(const ::std::string& key, double value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Object) {
        current->objectValues[key] = JSONValue(value);
    }
}

void JSONSerializer::WriteInt(const ::std::string& key, int value) {
    this->WriteDouble(key, static_cast<double>(value));
}

void JSONSerializer::WriteUInt(const ::std::string& key, uint32_t value) {
    this->WriteDouble(key, static_cast<double>(value));
}

void JSONSerializer::WriteInt64(const ::std::string& key, int64_t value) {
    this->WriteDouble(key, static_cast<double>(value));
}

void JSONSerializer::WriteUInt64(const ::std::string& key, uint64_t value) {
    this->WriteDouble(key, static_cast<double>(value));
}

void JSONSerializer::WriteFloat(const ::std::string& key, float value) {
    this->WriteDouble(key, static_cast<double>(value));
}

void JSONSerializer::WriteBool(const ::std::string& key, bool value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Object) {
        current->objectValues[key] = JSONValue(value);
    }
}

void JSONSerializer::WriteVector3d(const ::std::string& key, const Math::Vector3d& value) {
    this->BeginObject(key);
    this->WriteDouble(::std::string("x"), value.x);
    this->WriteDouble(::std::string("y"), value.y);
    this->WriteDouble(::std::string("z"), value.z);
    this->EndObject();
}

void JSONSerializer::WriteQuaterniond(const ::std::string& key, const Math::Quaterniond& value) {
    this->BeginObject(key);
    this->WriteDouble(::std::string("x"), value.x);
    this->WriteDouble(::std::string("y"), value.y);
    this->WriteDouble(::std::string("z"), value.z);
    this->WriteDouble(::std::string("w"), value.w);
    this->EndObject();
}

void JSONSerializer::WriteMatrix4d(const ::std::string& key, const Math::Matrix4d& value) {
    this->BeginArray(key);
    for (int i = 0; i < 16; ++i) {
        this->WriteArrayElementDouble(value.m[i]);
    }
    this->EndArray();
}

void JSONSerializer::BeginObject(const ::std::string& key) {
    auto* newObj = new JSONValue();
    newObj->type = JSONValueType::Object;
    
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current) {
        if (current->type == JSONValueType::Object) {
            current->objectValues[key] = *newObj;
            // Update reference
            current->objectValues[key].type = JSONValueType::Object;
            this->PushJson(&current->objectValues[key]);
        } else if (current->type == JSONValueType::Array) {
            current->arrayValues.push_back(*newObj);
            current->arrayValues.back().type = JSONValueType::Object;
            this->PushJson(&current->arrayValues.back());
        }
    }
    delete newObj;
}

void JSONSerializer::EndObject() {
    this->PopJson();
}

void JSONSerializer::BeginArray(const ::std::string& key) {
    auto* newArr = new JSONValue();
    newArr->type = JSONValueType::Array;
    
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Object) {
        current->objectValues[key] = *newArr;
        current->objectValues[key].type = JSONValueType::Array;
        this->PushJson(&current->objectValues[key]);
    }
    delete newArr;
}

void JSONSerializer::EndArray() {
    this->PopJson();
}

void JSONSerializer::WriteArrayElementString(const ::std::string& value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Array) {
        current->arrayValues.push_back(JSONValue(value));
    }
}

void JSONSerializer::WriteArrayElementInt(int value) {
    this->WriteArrayElementDouble(static_cast<double>(value));
}

void JSONSerializer::WriteArrayElementDouble(double value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Array) {
        current->arrayValues.push_back(JSONValue(value));
    }
}

void JSONSerializer::WriteArrayElementBool(bool value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Array) {
        current->arrayValues.push_back(JSONValue(value));
    }
}

void JSONSerializer::WriteStringValue(const ::std::string& value) {
    this->WriteArrayElementString(value);
}

void JSONSerializer::WriteIntValue(int value) {
    this->WriteArrayElementInt(value);
}

void JSONSerializer::WriteDoubleValue(double value) {
    this->WriteArrayElementDouble(value);
}

void JSONSerializer::WriteBoolValue(bool value) {
    this->WriteArrayElementBool(value);
}

// JSONDeserializer implementation
JSONDeserializer::JSONDeserializer() : m_rootJson(nullptr), m_arrayIndex(0) {
}

JSONDeserializer::JSONDeserializer(const ::std::string& jsonString) : m_rootJson(nullptr), m_arrayIndex(0) {
    LoadFromString(jsonString);
}

JSONDeserializer::~JSONDeserializer() {
    while (!this->m_jsonStack.empty()) {
        this->m_jsonStack.pop();
    }
    // Note: m_rootJson is owned by the stack or external, don't delete here
}

bool JSONDeserializer::LoadFromString(const ::std::string& jsonString) {
    // Clear existing state
    while (!this->m_jsonStack.empty()) {
        this->m_jsonStack.pop();
    }
    
    if (this->m_rootJson) {
        delete static_cast<JSONValue*>(this->m_rootJson);
        this->m_rootJson = nullptr;
    }
    
    // Parse JSON string
    this->m_rootJson = JSONParser::Parse(jsonString);
    if (!this->m_rootJson) {
        Core::Log::Error("Failed to parse JSON string");
        return false;
    }
    
    this->m_jsonStack.push(this->m_rootJson);
    this->m_arrayIndex = 0;
    return true;
}

void* JSONDeserializer::GetCurrentJson() const {
    if (this->m_jsonStack.empty()) return this->m_rootJson;
    return this->m_jsonStack.top();
}

void JSONDeserializer::PushJson(void* json) {
    this->m_jsonStack.push(json);
}

void JSONDeserializer::PopJson() {
    if (!this->m_jsonStack.empty()) {
        this->m_jsonStack.pop();
    }
    this->m_arrayIndex = 0;
}

bool JSONDeserializer::ReadString(const ::std::string& key, ::std::string& value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (!current || current->type != JSONValueType::Object) {
        return false;
    }
    
    auto it = current->objectValues.find(key);
    if (it != current->objectValues.end() && it->second.type == JSONValueType::String) {
        value = it->second.stringValue;
        return true;
    }
    
    return false;
}

bool JSONDeserializer::ReadInt(const ::std::string& key, int& value) {
    double d;
    if (this->ReadDouble(key, d)) {
        value = static_cast<int>(d);
        return true;
    }
    return false;
}

bool JSONDeserializer::ReadUInt(const ::std::string& key, uint32_t& value) {
    double d;
    if (this->ReadDouble(key, d)) {
        value = static_cast<uint32_t>(d);
        return true;
    }
    return false;
}

bool JSONDeserializer::ReadInt64(const ::std::string& key, int64_t& value) {
    double d;
    if (this->ReadDouble(key, d)) {
        value = static_cast<int64_t>(d);
        return true;
    }
    return false;
}

bool JSONDeserializer::ReadUInt64(const ::std::string& key, uint64_t& value) {
    double d;
    if (this->ReadDouble(key, d)) {
        value = static_cast<uint64_t>(d);
        return true;
    }
    return false;
}

bool JSONDeserializer::ReadFloat(const ::std::string& key, float& value) {
    double d;
    if (this->ReadDouble(key, d)) {
        value = static_cast<float>(d);
        return true;
    }
    return false;
}

bool JSONDeserializer::ReadDouble(const ::std::string& key, double& value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (!current || current->type != JSONValueType::Object) {
        return false;
    }
    
    auto it = current->objectValues.find(key);
    if (it != current->objectValues.end() && it->second.type == JSONValueType::Number) {
        value = it->second.numberValue;
        return true;
    }
    
    return false;
}

bool JSONDeserializer::ReadBool(const ::std::string& key, bool& value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (!current || current->type != JSONValueType::Object) {
        return false;
    }
    
    auto it = current->objectValues.find(key);
    if (it != current->objectValues.end() && it->second.type == JSONValueType::Boolean) {
        value = it->second.boolValue;
        return true;
    }
    
    return false;
}

bool JSONDeserializer::ReadVector3d(const ::std::string& key, Math::Vector3d& value) {
    if (!this->BeginObject(key)) return false;
    
    double x = 0.0, y = 0.0, z = 0.0;
    bool success = this->ReadDouble(::std::string("x"), x) && this->ReadDouble(::std::string("y"), y) && this->ReadDouble(::std::string("z"), z);
    
    this->EndObject();
    
    if (success) {
        value.x = x;
        value.y = y;
        value.z = z;
    }
    return success;
}

bool JSONDeserializer::ReadQuaterniond(const ::std::string& key, Math::Quaterniond& value) {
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

bool JSONDeserializer::ReadMatrix4d(const ::std::string& key, Math::Matrix4d& value) {
    if (!this->BeginArray(key)) return false;
    
    bool success = true;
    for (int i = 0; i < 16; ++i) {
        double d;
        if (!this->ReadArrayElementDouble(d)) {
            success = false;
            break;
        }
        value.m[i] = d;
    }
    
    this->EndArray();
    return success;
}

bool JSONDeserializer::BeginObject(const ::std::string& key) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (!current) {
        return false;
    }
    
    if (current->type == JSONValueType::Object) {
        auto it = current->objectValues.find(key);
        if (it != current->objectValues.end() && it->second.type == JSONValueType::Object) {
            this->PushJson(&it->second);
            return true;
        }
    } else if (current->type == JSONValueType::Array) {
        if (this->m_arrayIndex < current->arrayValues.size()) {
            auto& elem = current->arrayValues[this->m_arrayIndex];
            if (elem.type == JSONValueType::Object) {
                this->PushJson(&elem);
                this->m_arrayIndex++;
                return true;
            }
        }
    }
    
    return false;
}

void JSONDeserializer::EndObject() {
    this->PopJson();
}

bool JSONDeserializer::BeginArray(const ::std::string& key) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (!current || current->type != JSONValueType::Object) {
        return false;
    }
    
    auto it = current->objectValues.find(key);
    if (it != current->objectValues.end() && it->second.type == JSONValueType::Array) {
        this->PushJson(&it->second);
        this->m_arrayIndex = 0;
        return true;
    }
    
    return false;
}

void JSONDeserializer::EndArray() {
    this->PopJson();
    this->m_arrayIndex = 0;
}

size_t JSONDeserializer::GetArraySize() {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Array) {
        return current->arrayValues.size();
    }
    return 0;
}

bool JSONDeserializer::ReadArrayElementString(::std::string& value) {
    return this->ReadStringValue(value);
}

bool JSONDeserializer::ReadArrayElementInt(int& value) {
    return this->ReadIntValue(value);
}

bool JSONDeserializer::ReadArrayElementDouble(double& value) {
    return this->ReadDoubleValue(value);
}

bool JSONDeserializer::ReadArrayElementBool(bool& value) {
    return this->ReadBoolValue(value);
}

bool JSONDeserializer::ReadStringValue(::std::string& value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (!current) {
        return false;
    }
    
    if (current->type == JSONValueType::String) {
        value = current->stringValue;
        return true;
    } else if (current->type == JSONValueType::Array) {
        // Reading from array
        if (this->m_arrayIndex < current->arrayValues.size()) {
            auto& elem = current->arrayValues[this->m_arrayIndex];
            if (elem.type == JSONValueType::String) {
                value = elem.stringValue;
                this->m_arrayIndex++;
                return true;
            }
        }
    }
    
    return false;
}

bool JSONDeserializer::ReadIntValue(int& value) {
    double d;
    if (this->ReadDoubleValue(d)) {
        value = static_cast<int>(d);
        return true;
    }
    return false;
}

bool JSONDeserializer::ReadDoubleValue(double& value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Number) {
        value = current->numberValue;
        return true;
    }
    return false;
}

bool JSONDeserializer::ReadBoolValue(bool& value) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Boolean) {
        value = current->boolValue;
        return true;
    }
    return false;
}

bool JSONDeserializer::HasKey(const ::std::string& key) {
    auto* current = static_cast<JSONValue*>(this->GetCurrentJson());
    if (current && current->type == JSONValueType::Object) {
        return current->objectValues.find(key) != current->objectValues.end();
    }
    return false;
}

} // namespace Serialization
} // namespace Engine
