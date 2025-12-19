#pragma once

#include "../Utils/GUID.h"
#include "../Serialization/ISerializable.h"
#include <string>
#include <memory>

namespace Engine {
namespace Core {

/**
 * @brief ScriptableObject Base Class
 * 
 * Unity-style ScriptableObject for creating data assets
 * Similar to Unity's ScriptableObject
 */
class ScriptableObject : public Serialization::ISerializable {
public:
    ScriptableObject();
    virtual ~ScriptableObject();
    
    /**
     * @brief Get object name
     */
    const std::string& GetName() const { return name_; }
    
    /**
     * @brief Set object name
     */
    void SetName(const std::string& name) { name_ = name; }
    
    /**
     * @brief Get object GUID
     */
    const Utils::GUID& GetGUID() const { return guid_; }
    
    /**
     * @brief Set object GUID
     */
    void SetGUID(const Utils::GUID& guid) { guid_ = guid; }
    
    /**
     * @brief Get asset path
     */
    const std::string& GetPath() const { return path_; }
    
    /**
     * @brief Set asset path
     */
    void SetPath(const std::string& path) { path_ = path; }
    
    /**
     * @brief Create instance of ScriptableObject
     */
    virtual ScriptableObject* CreateInstance() = 0;
    
    /**
     * @brief Serialize object
     */
    void Serialize(Serialization::Serializer& serializer) override;
    
    /**
     * @brief Deserialize object
     */
    void Deserialize(Serialization::Deserializer& deserializer) override;

protected:
    std::string name_;
    Utils::GUID guid_;
    std::string path_;
};

/**
 * @brief Create ScriptableObject instance
 */
template<typename T>
T* CreateScriptableObjectInstance() {
    static_assert(std::is_base_of_v<ScriptableObject, T>, "T must inherit from ScriptableObject");
    return new T();
}

} // namespace Core
} // namespace Engine
