#pragma once

namespace Engine {
namespace Serialization {

// Forward declarations
class Serializer;
class Deserializer;

/**
 * @brief Serializable interface
 * 
 * Classes that implement this interface can be serialized and deserialized
 */
class ISerializable {
public:
    virtual ~ISerializable() = default;
    
    /**
     * @brief Serialize this object
     */
    virtual void Serialize(Serializer& serializer) = 0;
    
    /**
     * @brief Deserialize this object
     */
    virtual void Deserialize(Deserializer& deserializer) = 0;
};

} // namespace Serialization
} // namespace Engine
