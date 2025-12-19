#pragma once

#include <string>
#include <vector>
#include <functional>
#include <unordered_map>
#include <typeindex>
#include <memory>

namespace Engine {
namespace Core {
namespace Reflection {

/**
 * @brief Field Type
 */
enum class FieldType {
    Int,
    Float,
    Double,
    Bool,
    String,
    Vector3,
    Vector2,
    Vector4,
    Quaternion,
    Color,
    ObjectReference,
    Enum,
    Array,
    Struct,
    Unknown
};

/**
 * @brief Field Information
 */
struct FieldInfo {
    std::string name;
    FieldType type;
    size_t offset;  // Offset in bytes from object start
    bool isSerializable = true;
    bool isPublic = true;
    std::string typeName;  // For complex types
    
    // Accessors
    std::function<void*(void*)> getPtr;  // Get pointer to field
    std::function<int(void*)> getInt;
    std::function<float(void*)> getFloat;
    std::function<double(void*)> getDouble;
    std::function<bool(void*)> getBool;
    std::function<std::string(void*)> getString;
    
    std::function<void(void*, int)> setInt;
    std::function<void(void*, float)> setFloat;
    std::function<void(void*, double)> setDouble;
    std::function<void(void*, bool)> setBool;
    std::function<void(void*, const std::string&)> setString;
};

/**
 * @brief Property Information
 */
struct PropertyInfo {
    std::string name;
    FieldType type;
    bool isReadOnly = false;
    bool hasGetter = false;
    bool hasSetter = false;
    
    std::function<void*(void*)> getPtr;
    std::function<void(void*, void*)> setPtr;
};

/**
 * @brief Type Information
 */
struct TypeInfo {
    std::string name;
    std::string baseTypeName;
    std::vector<std::string> interfaceNames;
    std::vector<FieldInfo> fields;
    std::vector<PropertyInfo> properties;
    size_t size = 0;
    
    // Factory function
    std::function<void*()> createInstance;
    std::function<void(void*)> destroyInstance;
};

/**
 * @brief Reflection System
 * 
 * Provides runtime type information and reflection capabilities
 * Similar to Unity's reflection system
 */
class ReflectionSystem {
public:
    static ReflectionSystem& GetInstance();
    
    /**
     * @brief Register type information
     */
    template<typename T>
    void RegisterType(const std::string& typeName);
    
    /**
     * @brief Register type with custom TypeInfo
     */
    void RegisterType(const TypeInfo& typeInfo);
    
    /**
     * @brief Get type information
     */
    const TypeInfo* GetTypeInfo(const std::string& typeName) const;
    
    /**
     * @brief Get type information by type index
     */
    const TypeInfo* GetTypeInfo(const std::type_info& type) const;
    
    /**
     * @brief Get all fields for a type
     */
    std::vector<FieldInfo> GetFields(const std::string& typeName) const;
    
    /**
     * @brief Get all properties for a type
     */
    std::vector<PropertyInfo> GetProperties(const std::string& typeName) const;
    
    /**
     * @brief Get field by name
     */
    const FieldInfo* GetField(const std::string& typeName, const std::string& fieldName) const;
    
    /**
     * @brief Get property by name
     */
    const PropertyInfo* GetProperty(const std::string& typeName, const std::string& propertyName) const;
    
    /**
     * @brief Check if type is registered
     */
    bool IsTypeRegistered(const std::string& typeName) const;
    
    /**
     * @brief Get base type name
     */
    std::string GetBaseTypeName(const std::string& typeName) const;
    
    /**
     * @brief Check if type inherits from another type
     */
    bool IsSubclassOf(const std::string& typeName, const std::string& baseTypeName) const;
    
    /**
     * @brief Create instance of type
     */
    void* CreateInstance(const std::string& typeName) const;
    
    /**
     * @brief Destroy instance
     */
    void DestroyInstance(const std::string& typeName, void* instance) const;

private:
    ReflectionSystem() = default;
    ~ReflectionSystem() = default;
    ReflectionSystem(const ReflectionSystem&) = delete;
    ReflectionSystem& operator=(const ReflectionSystem&) = delete;
    
    std::unordered_map<std::string, TypeInfo> typeRegistry_;
    std::unordered_map<std::type_index, std::string> typeIndexToName_;
};

/**
 * @brief SerializeField Attribute
 * 
 * Mark field as serializable (similar to Unity's [SerializeField])
 */
struct SerializeField {
    SerializeField() = default;
};

/**
 * @brief Helper macro to register a field
 */
#define REGISTER_FIELD(type, fieldName, fieldType) \
    RegisterField(#fieldName, fieldType, offsetof(type, fieldName), \
                  [](void* obj) -> void* { return &static_cast<type*>(obj)->fieldName; })

/**
 * @brief Helper macro to register a property
 */
#define REGISTER_PROPERTY(type, propertyName, getter, setter) \
    RegisterProperty(#propertyName, \
                     [](void* obj) -> void* { return &static_cast<type*>(obj)->getter(); }, \
                     setter ? [](void* obj, void* value) { static_cast<type*>(obj)->setter(*static_cast<decltype(&type::getter)>(value)); } : nullptr)

} // namespace Reflection
} // namespace Core
} // namespace Engine
