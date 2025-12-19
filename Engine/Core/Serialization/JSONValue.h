#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <vector>
#include <map>

// Include Engine headers AFTER standard library (none needed here)

namespace Engine {
namespace Serialization {

// Simple JSON value type
enum class JSONValueType {
    Null,
    Object,
    Array,
    String,
    Number,
    Boolean
};

struct JSONValue {
    JSONValueType type = JSONValueType::Null;
    ::std::string stringValue;
    double numberValue = 0.0;
    bool boolValue = false;
    ::std::map<::std::string, JSONValue> objectValues;
    ::std::vector<JSONValue> arrayValues;
    
    JSONValue() = default;
    JSONValue(const ::std::string& str) : type(JSONValueType::String), stringValue(str) {}
    JSONValue(double num) : type(JSONValueType::Number), numberValue(num) {}
    JSONValue(bool b) : type(JSONValueType::Boolean), boolValue(b) {}
};

} // namespace Serialization
} // namespace Engine
