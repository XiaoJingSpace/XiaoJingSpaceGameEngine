#pragma once

#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Component/Component.h"
#include "../../Core/Math/Vector2d.h"
#include "../../Core/Math/Vector3d.h"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace Engine {
namespace UI {

/**
 * @brief Serialized Property
 * 
 * Unity-style serialized property for editing component properties
 * Similar to Unity's SerializedProperty
 */
class SerializedProperty {
public:
    enum class PropertyType {
        Integer,
        Float,
        Boolean,
        String,
        Vector2,
        Vector3,
        Vector4,
        Color,
        ObjectReference,
        Enum,
        Array,
        Generic
    };
    
    SerializedProperty();
    SerializedProperty(const SerializedProperty& other);
    ~SerializedProperty() = default;
    
    /**
     * @brief Get property name
     */
    const std::string& GetName() const { return name_; }
    
    /**
     * @brief Get property type
     */
    PropertyType GetPropertyType() const { return type_; }
    
    /**
     * @brief Get integer value
     */
    int GetIntValue() const;
    
    /**
     * @brief Set integer value
     */
    void SetIntValue(int value);
    
    /**
     * @brief Get float value
     */
    float GetFloatValue() const;
    
    /**
     * @brief Set float value
     */
    void SetFloatValue(float value);
    
    /**
     * @brief Get boolean value
     */
    bool GetBoolValue() const;
    
    /**
     * @brief Set boolean value
     */
    void SetBoolValue(bool value);
    
    /**
     * @brief Get string value
     */
    std::string GetStringValue() const;
    
    /**
     * @brief Set string value
     */
    void SetStringValue(const std::string& value);
    
    /**
     * @brief Get array element count
     */
    int GetArraySize() const;
    
    /**
     * @brief Get array element at index
     */
    SerializedProperty GetArrayElementAtIndex(int index);
    
    /**
     * @brief Find property by name
     */
    SerializedProperty FindPropertyRelative(const std::string& relativePath);
    
    /**
     * @brief Check if property is expanded
     */
    bool IsExpanded() const { return expanded_; }
    
    /**
     * @brief Set expanded state
     */
    void SetExpanded(bool expanded) { expanded_ = expanded; }
    
    /**
     * @brief Apply modified properties
     */
    void ApplyModifiedProperties();
    
    /**
     * @brief Check if property has multiple different values
     */
    bool HasMultipleDifferentValues() const { return hasMultipleValues_; }

    /**
     * @brief Get Vector2 value
     */
    Math::Vector2d GetVector2Value() const;
    
    /**
     * @brief Set Vector2 value
     */
    void SetVector2Value(const Math::Vector2d& value);
    
    /**
     * @brief Get Vector3 value
     */
    Math::Vector3d GetVector3Value() const;
    
    /**
     * @brief Set Vector3 value
     */
    void SetVector3Value(const Math::Vector3d& value);
    
    /**
     * @brief Get child properties (for nested objects)
     */
    std::vector<SerializedProperty>& GetChildren() { return children_; }
    const std::vector<SerializedProperty>& GetChildren() const { return children_; }
    
    /**
     * @brief Get parent property (for nested properties)
     */
    SerializedProperty* GetParent() { return parent_; }
    const SerializedProperty* GetParent() const { return parent_; }
    
    /**
     * @brief Set parent property
     */
    void SetParent(SerializedProperty* parent) { parent_ = parent; }
    
    /**
     * @brief Get property path (e.g., "position.x" or "materials[0]")
     */
    std::string GetPropertyPath() const;

private:
    std::string name_;
    PropertyType type_;
    void* dataPtr_ = nullptr;
    std::function<void(void*)> getter_;
    std::function<void(void*)> setter_;
    bool expanded_ = false;
    bool hasMultipleValues_ = false;
    
    // Array support
    std::function<size_t()> arraySizeGetter_;
    std::function<void*(size_t)> arrayElementGetter_;
    std::function<void(size_t, void*)> arrayElementSetter_;
    size_t elementSize_ = 0;
    
    // Nested properties
    std::vector<SerializedProperty> children_;
    SerializedProperty* parent_ = nullptr;
    
    // Property path for FindPropertyRelative
    std::string propertyPath_;
    
    friend class SerializedObject;
    
    // Internal constructor for creating properties
    SerializedProperty(const std::string& name, PropertyType type, void* dataPtr);
    SerializedProperty(const std::string& name, PropertyType type, void* dataPtr, 
                      std::function<size_t()> arraySizeGetter,
                      std::function<void*(size_t)> arrayElementGetter,
                      std::function<void(size_t, void*)> arrayElementSetter,
                      size_t elementSize);
    
    // Copy constructor implementation
    SerializedProperty& operator=(const SerializedProperty& other);
};

/**
 * @brief Serialized Object
 * 
 * Unity-style serialized object for editing component properties
 * Similar to Unity's SerializedObject
 */
class SerializedObject {
public:
    SerializedObject(Core::Component* component);
    SerializedObject(Core::GameObject* gameObject);
    SerializedObject(const std::vector<void*>& targets); // Multi-object editing
    ~SerializedObject() = default;
    
    /**
     * @brief Update serialized object from target
     */
    void Update();
    
    /**
     * @brief Apply modified properties to target
     */
    void ApplyModifiedProperties();
    
    /**
     * @brief Get property by name
     */
    SerializedProperty GetProperty(const std::string& name);
    
    /**
     * @brief Get iterator for all properties
     */
    class PropertyIterator {
    public:
        PropertyIterator(SerializedObject* obj);
        SerializedProperty Next();
        bool HasNext() const;
        
    private:
        SerializedObject* obj_;
        size_t currentIndex_;
    };
    
    /**
     * @brief Get target object (first target for multi-object)
     */
    void* GetTarget() const { return targets_.empty() ? nullptr : targets_[0]; }
    
    /**
     * @brief Get all targets (for multi-object editing)
     */
    const std::vector<void*>& GetTargets() const { return targets_; }
    
    /**
     * @brief Check if target is valid
     */
    bool IsValid() const { return !targets_.empty() && targets_[0] != nullptr; }
    
    /**
     * @brief Check if this is multi-object editing
     */
    bool IsMultiObjectEditing() const { return targets_.size() > 1; }

    /**
     * @brief Get all properties
     */
    const std::vector<SerializedProperty>& GetProperties() const { return properties_; }
    
    /**
     * @brief Find property by path (e.g., "position.x" or "materials[0]")
     */
    SerializedProperty FindProperty(const std::string& path);

private:
    std::vector<void*> targets_; // Support multiple targets for multi-object editing
    std::vector<SerializedProperty> properties_;
    
    void CollectProperties();
    void CollectComponentProperties(Core::Component* component);
    void CollectComponentPropertiesFallback(Core::Component* component, const std::string& typeName);
    void CollectGameObjectProperties(Core::GameObject* gameObject);
    void CollectTransformProperties(Core::GameObject* gameObject);
    
    // Enhanced nested object collection
    void CollectNestedProperties(SerializedProperty& parentProp, void* objectPtr, const std::string& basePath);
    
    // Multi-object editing helpers
    bool AreValuesEqual(const SerializedProperty& prop) const;
    void MergePropertyValues(SerializedProperty& prop) const;
    
    // Helper to create property
    SerializedProperty CreateProperty(const std::string& name, PropertyType type, void* dataPtr, const std::string& path = "");
    SerializedProperty CreateArrayProperty(const std::string& name, void* arrayPtr,
                                          std::function<size_t()> sizeGetter,
                                          std::function<void*(size_t)> elementGetter,
                                          std::function<void(size_t, void*)> elementSetter,
                                          size_t elementSize, const std::string& path = "");
};

} // namespace UI
} // namespace Engine
