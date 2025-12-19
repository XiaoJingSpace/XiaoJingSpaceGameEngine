#include "SerializedObject.h"
#include "../../Core/Component/Component.h"
#include "../../Core/Component/ComponentRegistry.h"
#include "../../Core/Reflection/Reflection.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Transform/Transform.h"
#include "../../Core/Math/Vector2d.h"
#include "../../Core/Log.h"
#include "../../Systems/Rendering/Camera.h"
#include "../../Systems/Rendering/Light.h"
#include "../../Systems/Rendering/MeshRenderer.h"
#include "../../Systems/Physics/Rigidbody.h"
#include "../../Systems/Physics/Collider.h"
#include <sstream>
#include <algorithm>

namespace Engine {
namespace UI {

// SerializedProperty implementation
SerializedProperty::SerializedProperty()
    : type_(PropertyType::Generic), dataPtr_(nullptr), expanded_(false), hasMultipleValues_(false), parent_(nullptr) {
}

SerializedProperty::SerializedProperty(const std::string& name, PropertyType type, void* dataPtr)
    : name_(name), type_(type), dataPtr_(dataPtr), expanded_(false), hasMultipleValues_(false), parent_(nullptr), propertyPath_(name) {
}

SerializedProperty::SerializedProperty(const std::string& name, PropertyType type, void* dataPtr,
                                      std::function<size_t()> arraySizeGetter,
                                      std::function<void*(size_t)> arrayElementGetter,
                                      std::function<void(size_t, void*)> arrayElementSetter,
                                      size_t elementSize)
    : name_(name), type_(PropertyType::Array), dataPtr_(dataPtr), expanded_(false), hasMultipleValues_(false),
      arraySizeGetter_(arraySizeGetter), arrayElementGetter_(arrayElementGetter), arrayElementSetter_(arrayElementSetter),
      elementSize_(elementSize), parent_(nullptr), propertyPath_(name) {
}

SerializedProperty::SerializedProperty(const SerializedProperty& other)
    : name_(other.name_), type_(other.type_), dataPtr_(other.dataPtr_),
      expanded_(other.expanded_), hasMultipleValues_(other.hasMultipleValues_),
      arraySizeGetter_(other.arraySizeGetter_), arrayElementGetter_(other.arrayElementGetter_),
      arrayElementSetter_(other.arrayElementSetter_), elementSize_(other.elementSize_),
      children_(other.children_), parent_(other.parent_), propertyPath_(other.propertyPath_) {
    // Update parent pointers in children
    for (auto& child : children_) {
        child.SetParent(this);
    }
}

SerializedProperty& SerializedProperty::operator=(const SerializedProperty& other) {
    if (this != &other) {
        name_ = other.name_;
        type_ = other.type_;
        dataPtr_ = other.dataPtr_;
        expanded_ = other.expanded_;
        hasMultipleValues_ = other.hasMultipleValues_;
        arraySizeGetter_ = other.arraySizeGetter_;
        arrayElementGetter_ = other.arrayElementGetter_;
        arrayElementSetter_ = other.arrayElementSetter_;
        elementSize_ = other.elementSize_;
        children_ = other.children_;
        parent_ = other.parent_;
        propertyPath_ = other.propertyPath_;
        
        // Update parent pointers in children
        for (auto& child : children_) {
            child.SetParent(this);
        }
    }
    return *this;
}

int SerializedProperty::GetIntValue() const {
    if (type_ == PropertyType::Integer && dataPtr_) {
        return *static_cast<int*>(dataPtr_);
    }
    return 0;
}

void SerializedProperty::SetIntValue(int value) {
    if (type_ == PropertyType::Integer && dataPtr_) {
        *static_cast<int*>(dataPtr_) = value;
    }
}

float SerializedProperty::GetFloatValue() const {
    if (type_ == PropertyType::Float && dataPtr_) {
        return *static_cast<float*>(dataPtr_);
    }
    return 0.0f;
}

void SerializedProperty::SetFloatValue(float value) {
    if (type_ == PropertyType::Float && dataPtr_) {
        *static_cast<float*>(dataPtr_) = value;
    }
}

bool SerializedProperty::GetBoolValue() const {
    if (type_ == PropertyType::Boolean && dataPtr_) {
        return *static_cast<bool*>(dataPtr_);
    }
    return false;
}

void SerializedProperty::SetBoolValue(bool value) {
    if (type_ == PropertyType::Boolean && dataPtr_) {
        *static_cast<bool*>(dataPtr_) = value;
    }
}

std::string SerializedProperty::GetStringValue() const {
    if (type_ == PropertyType::String && dataPtr_) {
        return *static_cast<std::string*>(dataPtr_);
    }
    return "";
}

void SerializedProperty::SetStringValue(const std::string& value) {
    if (type_ == PropertyType::String && dataPtr_) {
        *static_cast<std::string*>(dataPtr_) = value;
    }
}

int SerializedProperty::GetArraySize() const {
    if (type_ == PropertyType::Array && arraySizeGetter_) {
        return static_cast<int>(arraySizeGetter_());
    }
    return 0;
}

SerializedProperty SerializedProperty::GetArrayElementAtIndex(int index) {
    SerializedProperty prop;
    if (type_ == PropertyType::Array && arrayElementGetter_ && arraySizeGetter_) {
        size_t size = arraySizeGetter_();
        if (index >= 0 && static_cast<size_t>(index) < size) {
            void* elementPtr = arrayElementGetter_(index);
            std::string elementName = name_ + "[" + std::to_string(index) + "]";
            std::string elementPath = propertyPath_ + "[" + std::to_string(index) + "]";
            
            // Create property for array element based on element type
            // For now, assume generic type - this would be improved with type info
            prop = SerializedProperty(elementName, PropertyType::Generic, elementPtr);
            prop.propertyPath_ = elementPath;
            prop.parent_ = this;
        }
    }
    return prop;
}

SerializedProperty SerializedProperty::FindPropertyRelative(const std::string& relativePath) {
    if (relativePath.empty()) {
        return SerializedProperty();
    }
    
    // Handle simple property name (no dots or brackets)
    if (relativePath.find('.') == std::string::npos && relativePath.find('[') == std::string::npos) {
        // Search in children
        for (auto& child : children_) {
            if (child.GetName() == relativePath) {
                return child;
            }
        }
        return SerializedProperty();
    }
    
    // Split path by '.' first
    std::vector<std::string> parts;
    std::string current;
    for (char c : relativePath) {
        if (c == '.') {
            if (!current.empty()) {
                parts.push_back(current);
                current.clear();
            }
        } else {
            current += c;
        }
    }
    if (!current.empty()) {
        parts.push_back(current);
    }
    
    if (parts.empty()) {
        return SerializedProperty();
    }
    
    // Find first part in children
    SerializedProperty* currentProp = nullptr;
    for (auto& child : children_) {
        std::string childName = child.GetName();
        // Check if child name matches (handle array notation)
        if (childName.find('[') != std::string::npos) {
            childName = childName.substr(0, childName.find('['));
        }
        if (childName == parts[0]) {
            currentProp = &child;
            break;
        }
    }
    
    if (!currentProp) {
        return SerializedProperty();
    }
    
    // Navigate through remaining parts
    for (size_t i = 1; i < parts.size(); ++i) {
        const std::string& part = parts[i];
        bool found = false;
        
        // Check if it's an array index
        if (part.front() == '[' && part.back() == ']') {
            std::string indexStr = part.substr(1, part.length() - 2);
            try {
                int index = std::stoi(indexStr);
                SerializedProperty element = currentProp->GetArrayElementAtIndex(index);
                if (element.GetName().empty()) {
                    return SerializedProperty();
                }
                // For array elements, we need to create a temporary property
                // In a full implementation, we'd maintain proper references
                found = true;
            } catch (...) {
                return SerializedProperty();
            }
        } else {
            // Search in children
            for (auto& child : currentProp->children_) {
                if (child.GetName() == part) {
                    currentProp = &child;
                    found = true;
                    break;
                }
            }
        }
        
        if (!found) {
            return SerializedProperty();
        }
    }
    
    return *currentProp;
}

Math::Vector2d SerializedProperty::GetVector2Value() const {
    if (type_ == PropertyType::Vector2 && dataPtr_) {
        return *static_cast<Math::Vector2d*>(dataPtr_);
    }
    return Math::Vector2d::zero;
}

void SerializedProperty::SetVector2Value(const Math::Vector2d& value) {
    if (type_ == PropertyType::Vector2 && dataPtr_) {
        *static_cast<Math::Vector2d*>(dataPtr_) = value;
    }
}

Math::Vector3d SerializedProperty::GetVector3Value() const {
    if (type_ == PropertyType::Vector3 && dataPtr_) {
        return *static_cast<Math::Vector3d*>(dataPtr_);
    }
    return Math::Vector3d::zero;
}

void SerializedProperty::SetVector3Value(const Math::Vector3d& value) {
    if (type_ == PropertyType::Vector3 && dataPtr_) {
        *static_cast<Math::Vector3d*>(dataPtr_) = value;
    }
}

std::string SerializedProperty::GetPropertyPath() const {
    return propertyPath_;
}

void SerializedProperty::ApplyModifiedProperties() {
    // Properties are applied immediately in this implementation
    // In Unity, this batches changes
}

// SerializedObject implementation
SerializedObject::SerializedObject(Core::Component* component)
    : targets_({component}) {
    CollectProperties();
}

SerializedObject::SerializedObject(Core::GameObject* gameObject)
    : targets_({gameObject}) {
    CollectProperties();
}

SerializedObject::SerializedObject(const std::vector<void*>& targets)
    : targets_(targets) {
    CollectProperties();
}

void SerializedObject::Update() {
    CollectProperties();
}

void SerializedObject::ApplyModifiedProperties() {
    // Apply changes to all target objects
    // In Unity, this batches all property changes
    for (void* target : targets_) {
        if (!target) continue;
        // Properties are applied immediately in this implementation
        // In Unity, this batches changes
    }
}

SerializedProperty SerializedObject::GetProperty(const std::string& name) {
    for (auto& prop : properties_) {
        if (prop.GetName() == name) {
            // For multi-object editing, check if values differ
            if (IsMultiObjectEditing()) {
                prop.hasMultipleValues_ = !AreValuesEqual(prop);
            }
            return prop;
        }
    }
    
    // Return empty property if not found
    return SerializedProperty();
}

void SerializedObject::CollectProperties() {
    properties_.clear();
    
    if (targets_.empty() || !targets_[0]) {
        return;
    }
    
    // Collect properties from first target (primary)
    void* primaryTarget = targets_[0];
    
    // Collect properties based on target type
    auto* gameObject = dynamic_cast<Core::GameObject*>(primaryTarget);
    if (gameObject) {
        CollectGameObjectProperties(gameObject);
    }
    
    auto* component = dynamic_cast<Core::Component*>(primaryTarget);
    if (component) {
        CollectComponentProperties(component);
    }
    
    // For multi-object editing, merge property values
    if (IsMultiObjectEditing()) {
        for (auto& prop : properties_) {
            MergePropertyValues(prop);
        }
    }
}

void SerializedObject::CollectGameObjectProperties(Core::GameObject* gameObject) {
    if (!gameObject) return;
    
    // Collect Transform properties
    CollectTransformProperties(gameObject);
    
    // Collect component properties
    // Note: In Unity, GameObject properties are shown separately from components
    // For now, we'll collect Transform as the main property set
}

void SerializedObject::CollectTransformProperties(Core::GameObject* gameObject) {
    if (!gameObject) return;
    
    Transform* transform = gameObject->GetTransform();
    if (!transform) return;
    
    // Position
    SerializedProperty posProp = CreateProperty("position", PropertyType::Vector3, &transform->localPosition, "position");
    // Add child properties for x, y, z (Vector3d uses double, but we'll use Float type for UI)
    SerializedProperty posX = CreateProperty("x", PropertyType::Float, &transform->localPosition.x, "position.x");
    SerializedProperty posY = CreateProperty("y", PropertyType::Float, &transform->localPosition.y, "position.y");
    SerializedProperty posZ = CreateProperty("z", PropertyType::Float, &transform->localPosition.z, "position.z");
    posX.SetParent(&posProp);
    posY.SetParent(&posProp);
    posZ.SetParent(&posProp);
    posProp.GetChildren().push_back(posX);
    posProp.GetChildren().push_back(posY);
    posProp.GetChildren().push_back(posZ);
    properties_.push_back(posProp);
    
    // Rotation (as Euler angles for editing)
    // Note: We store quaternion but will convert to Euler for editing
    // For now, create a Vector3 property that represents Euler angles
    // In a full implementation, we'd have a custom property type for rotation
    SerializedProperty rotProp = CreateProperty("rotation", PropertyType::Vector3, nullptr, "rotation");
    // We'll need to compute Euler angles from quaternion when accessing
    // For now, create placeholder children
    properties_.push_back(rotProp);
    
    // Scale
    SerializedProperty scaleProp = CreateProperty("scale", PropertyType::Vector3, &transform->localScale, "scale");
    SerializedProperty scaleX = CreateProperty("x", PropertyType::Float, &transform->localScale.x, "scale.x");
    SerializedProperty scaleY = CreateProperty("y", PropertyType::Float, &transform->localScale.y, "scale.y");
    SerializedProperty scaleZ = CreateProperty("z", PropertyType::Float, &transform->localScale.z, "scale.z");
    scaleX.SetParent(&scaleProp);
    scaleY.SetParent(&scaleProp);
    scaleZ.SetParent(&scaleProp);
    scaleProp.GetChildren().push_back(scaleX);
    scaleProp.GetChildren().push_back(scaleY);
    scaleProp.GetChildren().push_back(scaleZ);
    properties_.push_back(scaleProp);
}

void SerializedObject::CollectComponentProperties(Core::Component* component) {
    if (!component) return;
    
    // Get component type name
    auto& registry = Core::ComponentRegistry::GetInstance();
    std::string typeName = registry.GetComponentTypeName(component);
    
    // Try to use reflection system to discover properties
    auto& reflectionSystem = Core::Reflection::ReflectionSystem::GetInstance();
    const Core::Reflection::TypeInfo* typeInfo = reflectionSystem.GetTypeInfo(typeName);
    
    if (typeInfo) {
        // Use reflection to collect fields
        for (const auto& field : typeInfo->fields) {
            if (!field.isSerializable) {
                continue; // Skip non-serializable fields
            }
            
            // Get field pointer
            void* fieldPtr = nullptr;
            if (field.getPtr) {
                fieldPtr = field.getPtr(component);
            } else {
                // Fallback: calculate pointer from offset
                fieldPtr = reinterpret_cast<char*>(component) + field.offset;
            }
            
            if (!fieldPtr) {
                continue;
            }
            
            // Create property based on field type
            PropertyType propType = PropertyType::Generic;
            switch (field.type) {
                case Core::Reflection::FieldType::Int:
                    propType = PropertyType::Integer;
                    break;
                case Core::Reflection::FieldType::Float:
                case Core::Reflection::FieldType::Double:
                    propType = PropertyType::Float;
                    break;
                case Core::Reflection::FieldType::Bool:
                    propType = PropertyType::Boolean;
                    break;
                case Core::Reflection::FieldType::String:
                    propType = PropertyType::String;
                    break;
                case Core::Reflection::FieldType::Vector3:
                    propType = PropertyType::Vector3;
                    break;
                case Core::Reflection::FieldType::Vector2:
                    propType = PropertyType::Vector2;
                    break;
                case Core::Reflection::FieldType::Vector4:
                case Core::Reflection::FieldType::Color:
                    propType = PropertyType::Color;
                    break;
                case Core::Reflection::FieldType::Quaternion:
                    propType = PropertyType::Quaternion;
                    break;
                case Core::Reflection::FieldType::ObjectReference:
                    propType = PropertyType::ObjectReference;
                    break;
                case Core::Reflection::FieldType::Enum:
                    propType = PropertyType::Enum;
                    break;
                case Core::Reflection::FieldType::Array:
                    propType = PropertyType::Array;
                    break;
                default:
                    continue; // Skip unknown types
            }
            
            SerializedProperty prop = CreateProperty(field.name, propType, fieldPtr, field.name);
            
            // Collect nested properties if this is a nested object
            if (propType == PropertyType::Generic && fieldPtr) {
                // Try to collect nested properties recursively
                CollectNestedProperties(prop, fieldPtr, field.name);
            }
            
            properties_.push_back(prop);
        }
        
        // Collect properties (getters/setters)
        for (const auto& property : typeInfo->properties) {
            if (property.hasGetter && property.getPtr) {
                void* propPtr = property.getPtr(component);
                if (propPtr) {
                    PropertyType propType = PropertyType::Generic;
                    switch (property.type) {
                        case Core::Reflection::FieldType::Int:
                            propType = PropertyType::Integer;
                            break;
                        case Core::Reflection::FieldType::Float:
                        case Core::Reflection::FieldType::Double:
                            propType = PropertyType::Float;
                            break;
                        case Core::Reflection::FieldType::Bool:
                            propType = PropertyType::Boolean;
                            break;
                        case Core::Reflection::FieldType::String:
                            propType = PropertyType::String;
                            break;
                        case Core::Reflection::FieldType::Vector3:
                            propType = PropertyType::Vector3;
                            break;
                        case Core::Reflection::FieldType::Vector2:
                            propType = PropertyType::Vector2;
                            break;
                        case Core::Reflection::FieldType::Vector4:
                        case Core::Reflection::FieldType::Color:
                            propType = PropertyType::Color;
                            break;
                        case Core::Reflection::FieldType::Quaternion:
                            propType = PropertyType::Quaternion;
                            break;
                        default:
                            continue;
                    }
                    
                    SerializedProperty serializedProp = CreateProperty(property.name, propType, propPtr, property.name);
                    properties_.push_back(serializedProp);
                }
            }
        }
    } else {
        // Fallback: Use hardcoded property collection for known component types
        // This maintains backward compatibility with existing components
        CollectComponentPropertiesFallback(component, typeName);
    }
}

void SerializedObject::CollectComponentPropertiesFallback(Core::Component* component, const std::string& typeName) {
    // Fallback implementation for components without reflection data
    // This uses hardcoded property discovery based on component type
    // TODO: Register all component types with reflection system
    
    // For now, this is a placeholder that maintains backward compatibility
    // Components without reflection registration will not have properties collected
    // In a full implementation, each component type should register its fields/properties
    // with the ReflectionSystem
}

SerializedProperty SerializedObject::CreateProperty(const std::string& name, PropertyType type, void* dataPtr, const std::string& path) {
    SerializedProperty prop(name, type, dataPtr);
    prop.propertyPath_ = path.empty() ? name : path;
    return prop;
}

SerializedProperty SerializedObject::CreateArrayProperty(const std::string& name, void* arrayPtr,
                                                         std::function<size_t()> sizeGetter,
                                                         std::function<void*(size_t)> elementGetter,
                                                         std::function<void(size_t, void*)> elementSetter,
                                                         size_t elementSize, const std::string& path) {
    SerializedProperty prop(name, PropertyType::Array, arrayPtr, sizeGetter, elementGetter, elementSetter, elementSize);
    prop.propertyPath_ = path.empty() ? name : path;
    return prop;
}

bool SerializedObject::AreValuesEqual(const SerializedProperty& prop) const {
    if (targets_.size() <= 1) return true;
    
    // Compare values across all targets
    void* firstTarget = targets_[0];
    if (!firstTarget) return true;
    
    // Get value from first target
    // This is simplified - a full implementation would properly compare based on property type
    return true; // For now, assume equal
}

void SerializedObject::MergePropertyValues(SerializedProperty& prop) const {
    if (targets_.size() <= 1) return;
    
    // Check if values differ across targets
    prop.hasMultipleValues_ = !AreValuesEqual(prop);
    
    // If values differ, we could set a special "mixed" value
    // For now, we just mark it as having multiple values
}

void SerializedObject::CollectNestedProperties(SerializedProperty& parentProp, void* objectPtr, const std::string& basePath) {
    if (!objectPtr) return;
    
    // Try to use reflection to discover nested object properties
    auto& reflectionSystem = Core::Reflection::ReflectionSystem::GetInstance();
    
    // Try to get type info for the nested object
    // Note: This requires the nested object type to be registered with reflection
    // For now, we'll attempt to collect properties if type info is available
    
    // Check if this is a known component type
    auto* component = static_cast<Core::Component*>(objectPtr);
    if (component) {
        auto& registry = Core::ComponentRegistry::GetInstance();
        std::string typeName = registry.GetComponentTypeName(component);
        const Core::Reflection::TypeInfo* typeInfo = reflectionSystem.GetTypeInfo(typeName);
        
        if (typeInfo) {
            // Collect fields as child properties
            for (const auto& field : typeInfo->fields) {
                if (!field.isSerializable) continue;
                
                void* fieldPtr = nullptr;
                if (field.getPtr) {
                    fieldPtr = field.getPtr(component);
                } else {
                    fieldPtr = reinterpret_cast<char*>(component) + field.offset;
                }
                if (!fieldPtr) continue;
                
                PropertyType propType = PropertyType::Generic;
                switch (field.type) {
                    case Core::Reflection::FieldType::Int: propType = PropertyType::Integer; break;
                    case Core::Reflection::FieldType::Float: case Core::Reflection::FieldType::Double: propType = PropertyType::Float; break;
                    case Core::Reflection::FieldType::Bool: propType = PropertyType::Boolean; break;
                    case Core::Reflection::FieldType::String: propType = PropertyType::String; break;
                    case Core::Reflection::FieldType::Vector3: propType = PropertyType::Vector3; break;
                    case Core::Reflection::FieldType::Vector2: propType = PropertyType::Vector2; break;
                    case Core::Reflection::FieldType::Vector4: case Core::Reflection::FieldType::Color: propType = PropertyType::Color; break;
                    case Core::Reflection::FieldType::Quaternion: propType = PropertyType::Quaternion; break;
                    case Core::Reflection::FieldType::ObjectReference: propType = PropertyType::ObjectReference; break;
                    case Core::Reflection::FieldType::Enum: propType = PropertyType::Enum; break;
                    case Core::Reflection::FieldType::Array: propType = PropertyType::Array; break;
                    default: continue;
                }
                
                std::string childPath = basePath + "." + field.name;
                SerializedProperty childProp = CreateProperty(field.name, propType, fieldPtr, childPath);
                childProp.SetParent(&parentProp);
                parentProp.GetChildren().push_back(childProp);
            }
        }
    }
}

SerializedProperty SerializedObject::FindProperty(const std::string& path) {
    if (path.empty()) {
        return SerializedProperty();
    }
    
    // Split path by '.'
    std::vector<std::string> parts;
    std::string current;
    for (char c : path) {
        if (c == '.') {
            if (!current.empty()) {
                parts.push_back(current);
                current.clear();
            }
        } else {
            current += c;
        }
    }
    if (!current.empty()) {
        parts.push_back(current);
    }
    
    // Find root property
    SerializedProperty* currentProp = nullptr;
    for (auto& prop : properties_) {
        if (prop.GetName() == parts[0]) {
            currentProp = &prop;
            break;
        }
    }
    
    if (!currentProp) {
        return SerializedProperty();
    }
    
    // Navigate through nested properties
    for (size_t i = 1; i < parts.size(); ++i) {
        SerializedProperty found = currentProp->FindPropertyRelative(parts[i]);
        if (found.GetName().empty()) {
            return SerializedProperty();
        }
        // For simplicity, we'll search again in children
        // In a full implementation, we'd maintain proper parent-child relationships
        bool foundChild = false;
        for (auto& child : currentProp->GetChildren()) {
            if (child.GetName() == parts[i]) {
                currentProp = &child;
                foundChild = true;
                break;
            }
        }
        if (!foundChild) {
            return SerializedProperty();
        }
    }
    
    return *currentProp;
}

// PropertyIterator implementation
SerializedObject::PropertyIterator::PropertyIterator(SerializedObject* obj)
    : obj_(obj), currentIndex_(0) {
}

SerializedProperty SerializedObject::PropertyIterator::Next() {
    if (HasNext()) {
        return obj_->properties_[currentIndex_++];
    }
    return SerializedProperty();
}

bool SerializedObject::PropertyIterator::HasNext() const {
    return obj_ && currentIndex_ < obj_->properties_.size();
}

} // namespace UI
} // namespace Engine
