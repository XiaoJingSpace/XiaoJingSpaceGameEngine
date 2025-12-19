// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <fstream>
#include <sstream>
#include <cctype>
#include <cmath>

// Include Engine headers AFTER standard library
#include "JSONParser.h"
#include "JSONValue.h"

namespace Engine {
namespace Serialization {

void JSONParser::SkipWhitespace(const ::std::string& json, size_t& pos) {
    while (pos < json.length() && ::std::isspace(static_cast<unsigned char>(json[pos]))) {
        pos++;
    }
}

::std::string JSONParser::UnescapeString(const ::std::string& str) {
    ::std::string result;
    result.reserve(str.length());
    
    for (size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '\\' && i + 1 < str.length()) {
            switch (str[i + 1]) {
                case '"': result += '"'; i++; break;
                case '\\': result += '\\'; i++; break;
                case '/': result += '/'; i++; break;
                case 'b': result += '\b'; i++; break;
                case 'f': result += '\f'; i++; break;
                case 'n': result += '\n'; i++; break;
                case 'r': result += '\r'; i++; break;
                case 't': result += '\t'; i++; break;
                case 'u':
                    // Simple Unicode escape (simplified - doesn't handle all cases)
                    if (i + 5 < str.length()) {
                        // Skip Unicode escape for now
                        i += 5;
                    }
                    break;
                default:
                    result += str[i];
                    break;
            }
        } else {
            result += str[i];
        }
    }
    
    return result;
}

JSONValue* JSONParser::ParseString(const ::std::string& json, size_t& pos) {
    if (pos >= json.length() || json[pos] != '"') {
        return nullptr;
    }
    
    pos++; // Skip opening quote
    ::std::string value;
    
    while (pos < json.length()) {
        if (json[pos] == '"') {
            pos++; // Skip closing quote
            JSONValue* result = new JSONValue();
            result->type = JSONValueType::String;
            result->stringValue = UnescapeString(value);
            return result;
        } else if (json[pos] == '\\' && pos + 1 < json.length()) {
            // Handle escape sequences
            value += json[pos];
            value += json[pos + 1];
            pos += 2;
        } else {
            value += json[pos];
            pos++;
        }
    }
    
    return nullptr; // Unterminated string
}

JSONValue* JSONParser::ParseNumber(const ::std::string& json, size_t& pos) {
    size_t start = pos;
    bool hasDecimal = false;
    bool hasExponent = false;
    
    if (pos < json.length() && json[pos] == '-') {
        pos++;
    }
    
    if (pos >= json.length() || !::std::isdigit(static_cast<unsigned char>(json[pos]))) {
        return nullptr;
    }
    
    while (pos < json.length()) {
        char c = json[pos];
        if (::std::isdigit(static_cast<unsigned char>(c))) {
            pos++;
        } else if (c == '.' && !hasDecimal && !hasExponent) {
            hasDecimal = true;
            pos++;
            if (pos >= json.length() || !::std::isdigit(static_cast<unsigned char>(json[pos]))) {
                return nullptr;
            }
        } else if ((c == 'e' || c == 'E') && !hasExponent) {
            hasExponent = true;
            pos++;
            if (pos < json.length() && (json[pos] == '+' || json[pos] == '-')) {
                pos++;
            }
            if (pos >= json.length() || !::std::isdigit(static_cast<unsigned char>(json[pos]))) {
                return nullptr;
            }
        } else {
            break;
        }
    }
    
    ::std::string numStr = json.substr(start, pos - start);
    try {
        double value = ::std::stod(numStr);
        JSONValue* result = new JSONValue();
        result->type = JSONValueType::Number;
        result->numberValue = value;
        return result;
    } catch (...) {
        return nullptr;
    }
}

JSONValue* JSONParser::ParseBoolean(const ::std::string& json, size_t& pos) {
    if (json.substr(pos, 4) == "true") {
        pos += 4;
        JSONValue* result = new JSONValue();
        result->type = JSONValueType::Boolean;
        result->boolValue = true;
        return result;
    } else if (json.substr(pos, 5) == "false") {
        pos += 5;
        JSONValue* result = new JSONValue();
        result->type = JSONValueType::Boolean;
        result->boolValue = false;
        return result;
    }
    return nullptr;
}

JSONValue* JSONParser::ParseNull(const ::std::string& json, size_t& pos) {
    if (json.substr(pos, 4) == "null") {
        pos += 4;
        JSONValue* result = new JSONValue();
        result->type = JSONValueType::Null;
        return result;
    }
    return nullptr;
}

JSONValue* JSONParser::ParseObject(const ::std::string& json, size_t& pos) {
    if (pos >= json.length() || json[pos] != '{') {
        return nullptr;
    }
    
    pos++; // Skip '{'
    SkipWhitespace(json, pos);
    
    JSONValue* result = new JSONValue();
    result->type = JSONValueType::Object;
    
    if (pos < json.length() && json[pos] == '}') {
        pos++; // Empty object
        return result;
    }
    
    while (pos < json.length()) {
        SkipWhitespace(json, pos);
        
        // Parse key
        JSONValue* keyValue = ParseString(json, pos);
        if (!keyValue) {
            delete result;
            return nullptr;
        }
        
        ::std::string key = keyValue->stringValue;
        delete keyValue;
        
        SkipWhitespace(json, pos);
        
        // Expect ':'
        if (pos >= json.length() || json[pos] != ':') {
            delete result;
            return nullptr;
        }
        pos++;
        SkipWhitespace(json, pos);
        
        // Parse value
        JSONValue* value = ParseValue(json, pos);
        if (!value) {
            delete result;
            return nullptr;
        }
        
        result->objectValues[key] = *value;
        delete value;
        
        SkipWhitespace(json, pos);
        
        if (pos >= json.length()) {
            delete result;
            return nullptr;
        }
        
        if (json[pos] == '}') {
            pos++;
            return result;
        } else if (json[pos] == ',') {
            pos++;
            SkipWhitespace(json, pos);
        } else {
            delete result;
            return nullptr;
        }
    }
    
    delete result;
    return nullptr; // Unterminated object
}

JSONValue* JSONParser::ParseArray(const ::std::string& json, size_t& pos) {
    if (pos >= json.length() || json[pos] != '[') {
        return nullptr;
    }
    
    pos++; // Skip '['
    SkipWhitespace(json, pos);
    
    JSONValue* result = new JSONValue();
    result->type = JSONValueType::Array;
    
    if (pos < json.length() && json[pos] == ']') {
        pos++; // Empty array
        return result;
    }
    
    while (pos < json.length()) {
        SkipWhitespace(json, pos);
        
        JSONValue* value = ParseValue(json, pos);
        if (!value) {
            delete result;
            return nullptr;
        }
        
        result->arrayValues.push_back(*value);
        delete value;
        
        SkipWhitespace(json, pos);
        
        if (pos >= json.length()) {
            delete result;
            return nullptr;
        }
        
        if (json[pos] == ']') {
            pos++;
            return result;
        } else if (json[pos] == ',') {
            pos++;
            SkipWhitespace(json, pos);
        } else {
            delete result;
            return nullptr;
        }
    }
    
    delete result;
    return nullptr; // Unterminated array
}

JSONValue* JSONParser::ParseValue(const ::std::string& json, size_t& pos) {
    SkipWhitespace(json, pos);
    
    if (pos >= json.length()) {
        return nullptr;
    }
    
    char c = json[pos];
    
    if (c == '{') {
        return ParseObject(json, pos);
    } else if (c == '[') {
        return ParseArray(json, pos);
    } else if (c == '"') {
        return ParseString(json, pos);
    } else if (c == '-' || ::std::isdigit(static_cast<unsigned char>(c))) {
        return ParseNumber(json, pos);
    } else if (c == 't' || c == 'f') {
        return ParseBoolean(json, pos);
    } else if (c == 'n') {
        return ParseNull(json, pos);
    }
    
    return nullptr;
}

JSONValue* JSONParser::Parse(const ::std::string& jsonString) {
    size_t pos = 0;
    SkipWhitespace(jsonString, pos);
    
    JSONValue* result = ParseValue(jsonString, pos);
    
    if (result) {
        SkipWhitespace(jsonString, pos);
        if (pos < jsonString.length()) {
            // Extra characters after JSON
            delete result;
            return nullptr;
        }
    }
    
    return result;
}

JSONValue* JSONParser::ParseFromFile(const ::std::string& filePath) {
    ::std::ifstream file(filePath);
    if (!file.is_open()) {
        return nullptr;
    }
    
    ::std::ostringstream oss;
    oss << file.rdbuf();
    file.close();
    
    return Parse(oss.str());
}

} // namespace Serialization
} // namespace Engine
