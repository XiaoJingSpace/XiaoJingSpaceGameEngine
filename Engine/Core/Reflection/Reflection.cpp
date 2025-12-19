#include "Reflection.h"
#include "../Component/Component.h"
#include "../Log.h"
#include <cstring>

namespace Engine {
namespace Core {
namespace Reflection {

ReflectionSystem& ReflectionSystem::GetInstance() {
    static ReflectionSystem instance;
    return instance;
}

void ReflectionSystem::RegisterType(const TypeInfo& typeInfo) {
    typeRegistry_[typeInfo.name] = typeInfo;
}

const TypeInfo* ReflectionSystem::GetTypeInfo(const std::string& typeName) const {
    auto it = typeRegistry_.find(typeName);
    if (it != typeRegistry_.end()) {
        return &it->second;
    }
    return nullptr;
}

const TypeInfo* ReflectionSystem::GetTypeInfo(const std::type_info& type) const {
    std::type_index typeIdx(type);
    auto it = typeIndexToName_.find(typeIdx);
    if (it != typeIndexToName_.end()) {
        return GetTypeInfo(it->second);
    }
    return nullptr;
}

std::vector<FieldInfo> ReflectionSystem::GetFields(const std::string& typeName) const {
    const TypeInfo* typeInfo = GetTypeInfo(typeName);
    if (typeInfo) {
        return typeInfo->fields;
    }
    return {};
}

std::vector<PropertyInfo> ReflectionSystem::GetProperties(const std::string& typeName) const {
    const TypeInfo* typeInfo = GetTypeInfo(typeName);
    if (typeInfo) {
        return typeInfo->properties;
    }
    return {};
}

const FieldInfo* ReflectionSystem::GetField(const std::string& typeName, const std::string& fieldName) const {
    const TypeInfo* typeInfo = GetTypeInfo(typeName);
    if (!typeInfo) {
        return nullptr;
    }
    
    for (const auto& field : typeInfo->fields) {
        if (field.name == fieldName) {
            return &field;
        }
    }
    
    return nullptr;
}

const PropertyInfo* ReflectionSystem::GetProperty(const std::string& typeName, const std::string& propertyName) const {
    const TypeInfo* typeInfo = GetTypeInfo(typeName);
    if (!typeInfo) {
        return nullptr;
    }
    
    for (const auto& prop : typeInfo->properties) {
        if (prop.name == propertyName) {
            return &prop;
        }
    }
    
    return nullptr;
}

bool ReflectionSystem::IsTypeRegistered(const std::string& typeName) const {
    return typeRegistry_.find(typeName) != typeRegistry_.end();
}

std::string ReflectionSystem::GetBaseTypeName(const std::string& typeName) const {
    const TypeInfo* typeInfo = GetTypeInfo(typeName);
    if (typeInfo) {
        return typeInfo->baseTypeName;
    }
    return "";
}

bool ReflectionSystem::IsSubclassOf(const std::string& typeName, const std::string& baseTypeName) const {
    std::string currentType = typeName;
    
    while (!currentType.empty()) {
        if (currentType == baseTypeName) {
            return true;
        }
        
        currentType = GetBaseTypeName(currentType);
    }
    
    return false;
}

void* ReflectionSystem::CreateInstance(const std::string& typeName) const {
    const TypeInfo* typeInfo = GetTypeInfo(typeName);
    if (typeInfo && typeInfo->createInstance) {
        return typeInfo->createInstance();
    }
    return nullptr;
}

void ReflectionSystem::DestroyInstance(const std::string& typeName, void* instance) const {
    const TypeInfo* typeInfo = GetTypeInfo(typeName);
    if (typeInfo && typeInfo->destroyInstance && instance) {
        typeInfo->destroyInstance(instance);
    }
}

// Template implementation
template<typename T>
void ReflectionSystem::RegisterType(const std::string& typeName) {
    TypeInfo typeInfo;
    typeInfo.name = typeName;
    typeInfo.size = sizeof(T);
    
    // Set factory functions
    typeInfo.createInstance = []() -> void* {
        return new T();
    };
    
    typeInfo.destroyInstance = [](void* instance) {
        delete static_cast<T*>(instance);
    };
    
    // Try to get base type name
    if constexpr (std::is_base_of_v<Component, T>) {
        typeInfo.baseTypeName = "Component";
    }
    
    // Register type
    typeRegistry_[typeName] = typeInfo;
    typeIndexToName_[std::type_index(typeid(T))] = typeName;
}

} // namespace Reflection
} // namespace Core
} // namespace Engine
