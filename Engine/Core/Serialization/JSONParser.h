#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <memory>

// Include Engine headers AFTER standard library
#include "JSONValue.h"

namespace Engine {
namespace Serialization {

/**
 * @brief Simple JSON Parser
 * 
 * Parses JSON strings into JSONValue structure.
 * This is a basic implementation - for production use, consider nlohmann/json.
 */
class JSONParser {
public:
    /**
     * @brief Parse JSON string into JSONValue
     * @param jsonString JSON string to parse
     * @return Parsed JSONValue, or nullptr on error
     */
    static JSONValue* Parse(const ::std::string& jsonString);
    
    /**
     * @brief Parse JSON from file
     * @param filePath Path to JSON file
     * @return Parsed JSONValue, or nullptr on error
     */
    static JSONValue* ParseFromFile(const ::std::string& filePath);

private:
    static JSONValue* ParseValue(const ::std::string& json, size_t& pos);
    static JSONValue* ParseObject(const ::std::string& json, size_t& pos);
    static JSONValue* ParseArray(const ::std::string& json, size_t& pos);
    static JSONValue* ParseString(const ::std::string& json, size_t& pos);
    static JSONValue* ParseNumber(const ::std::string& json, size_t& pos);
    static JSONValue* ParseBoolean(const ::std::string& json, size_t& pos);
    static JSONValue* ParseNull(const ::std::string& json, size_t& pos);
    
    static void SkipWhitespace(const ::std::string& json, size_t& pos);
    static ::std::string UnescapeString(const ::std::string& str);
};

} // namespace Serialization
} // namespace Engine
