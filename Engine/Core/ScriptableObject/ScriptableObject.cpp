#include "ScriptableObject.h"
#include "../Utils/GUID.h"
#include "../Serialization/Serializer.h"
#include "../Serialization/Deserializer.h"

namespace Engine {
namespace Core {

ScriptableObject::ScriptableObject() 
    : guid_(Utils::GUID::Generate()) {
}

ScriptableObject::~ScriptableObject() {
}

void ScriptableObject::Serialize(Serialization::Serializer& serializer) {
    serializer.BeginObject("ScriptableObject");
    serializer.WriteString("name", name_);
    serializer.WriteString("guid", guid_.ToString());
    serializer.WriteString("path", path_);
    serializer.EndObject();
}

void ScriptableObject::Deserialize(Serialization::Deserializer& deserializer) {
    if (deserializer.BeginObject("ScriptableObject")) {
        deserializer.ReadString("name", name_);
        std::string guidStr;
        if (deserializer.ReadString("guid", guidStr)) {
            guid_ = Utils::GUID::FromString(guidStr);
        }
        deserializer.ReadString("path", path_);
        deserializer.EndObject();
    }
}

} // namespace Core
} // namespace Engine
