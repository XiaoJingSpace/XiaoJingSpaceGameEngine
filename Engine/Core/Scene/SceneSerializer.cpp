// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <fstream>
#include <sstream>
#include <memory>

// Include Engine headers AFTER standard library
#include "SceneSerializer.h"
#include "Scene.h"
#include "../GameObject/GameObjectSerializer.h"
#include "../GameObject/GameObjectData.h"
#include "../GameObject/GameObject.h"
#include "../Serialization/JSONSerializer.h"
#include "../Serialization/BinarySerializer.h"
#include "../Platform/PlatformManager.h"

namespace Engine {
namespace Core {

bool SceneSerializer::SaveScene(Engine::Scene* scene, const ::std::string& path,
                                Serialization::SerializationFormat format) {
    if (!scene) {
        return false;
    }
    
    if (format == Serialization::SerializationFormat::JSON) {
        Serialization::JSONSerializer serializer;
        
        serializer.BeginObject("Scene");
        serializer.WriteString("name", scene->GetName());
        serializer.BeginArray("gameObjects");
        
        // Serialize all root GameObjects
        auto rootObjects = scene->GetRootGameObjects();
        for (Engine::GameObject* go : rootObjects) {
            if (go) {
                auto data = GameObjectSerializer::Serialize(go);
                if (data) {
                    // Serialize as array element (no key)
                    serializer.BeginObject("");
                    data->Serialize(serializer);
                    serializer.EndObject();
                }
            }
        }
        
        serializer.EndArray();
        serializer.EndObject();
        
        ::std::ofstream file(path);
        if (!file.is_open()) {
            return false;
        }
        file << serializer.GetJSONString();
        file.close();
        return true;
    } else {
        Serialization::BinarySerializer serializer;
        
        serializer.BeginObject("Scene");
        serializer.WriteString("name", scene->GetName());
        serializer.BeginArray("gameObjects");
        
        auto rootObjects = scene->GetRootGameObjects();
        for (Engine::GameObject* go : rootObjects) {
            if (go) {
                auto data = GameObjectSerializer::Serialize(go);
                if (data) {
                    serializer.BeginObject("");
                    data->Serialize(serializer);
                    serializer.EndObject();
                }
            }
        }
        
        serializer.EndArray();
        serializer.EndObject();
        
        return serializer.SaveToFile(path);
    }
}

Engine::Scene* SceneSerializer::LoadScene(const ::std::string& path) {
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform || !platform->FileExists(path)) {
        return nullptr;
    }
    
    // Detect format from extension
    ::std::string ext = path.substr(path.find_last_of('.') + 1);
    bool isBinary = (ext == "bin" || ext == "binary");
    
    Engine::Scene* scene = new Engine::Scene();
    
    if (isBinary) {
        Serialization::BinaryDeserializer deserializer(path);
        if (!deserializer.LoadFromFile(path)) {
            delete scene;
            return nullptr;
        }
        
        if (!deserializer.BeginObject("Scene")) {
            delete scene;
            return nullptr;
        }
        
        ::std::string sceneName;
        deserializer.ReadString("name", sceneName);
        scene->SetName(sceneName);
        
        if (deserializer.BeginArray("gameObjects")) {
            size_t count = deserializer.GetArraySize();
            for (size_t i = 0; i < count; ++i) {
                if (deserializer.BeginObject("")) {
                    auto data = ::std::make_unique<GameObjectData>();
                    data->Deserialize(deserializer);
                    data->CreateGameObject(scene);
                    deserializer.EndObject();
                }
            }
            deserializer.EndArray();
        }
        
        deserializer.EndObject();
    } else {
        // Read JSON file
        ::std::ifstream file(path);
        if (!file.is_open()) {
            delete scene;
            return nullptr;
        }
        
        ::std::stringstream buffer;
        buffer << file.rdbuf();
        file.close();
        
        Serialization::JSONDeserializer deserializer(buffer.str());
        if (!deserializer.LoadFromString(buffer.str())) {
            delete scene;
            return nullptr;
        }
        
        if (!deserializer.BeginObject("Scene")) {
            delete scene;
            return nullptr;
        }
        
        ::std::string sceneName;
        deserializer.ReadString("name", sceneName);
        scene->SetName(sceneName);
        
        if (deserializer.BeginArray("gameObjects")) {
            size_t count = deserializer.GetArraySize();
            for (size_t i = 0; i < count; ++i) {
                if (deserializer.BeginObject("")) {
                    auto data = ::std::make_unique<GameObjectData>();
                    data->Deserialize(deserializer);
                    data->CreateGameObject(scene);
                    deserializer.EndObject();
                }
            }
            deserializer.EndArray();
        }
        
        deserializer.EndObject();
    }
    
    return scene;
}

::std::string SceneSerializer::SerializeToString(Engine::Scene* scene) {
    if (!scene) {
        return "{}";
    }
    
    Serialization::JSONSerializer serializer;
    
    serializer.BeginObject("Scene");
    serializer.WriteString("name", scene->GetName());
    serializer.BeginArray("gameObjects");
    
    auto rootObjects = scene->GetRootGameObjects();
    for (Engine::GameObject* go : rootObjects) {
        if (go) {
            auto data = GameObjectSerializer::Serialize(go);
            if (data) {
                data->Serialize(serializer);
            }
        }
    }
    
    serializer.EndArray();
    serializer.EndObject();
    
    return serializer.GetJSONString();
}

Engine::Scene* SceneSerializer::DeserializeFromString(const ::std::string& jsonString) {
    Engine::Scene* scene = new Engine::Scene();
    
    Serialization::JSONDeserializer deserializer(jsonString);
    if (!deserializer.LoadFromString(jsonString)) {
        delete scene;
        return nullptr;
    }
    
    if (!deserializer.BeginObject("Scene")) {
        delete scene;
        return nullptr;
    }
    
    ::std::string sceneName;
    deserializer.ReadString("name", sceneName);
    scene->SetName(sceneName);
    
    if (deserializer.BeginArray("gameObjects")) {
        size_t count = deserializer.GetArraySize();
        for (size_t i = 0; i < count; ++i) {
            auto data = ::std::make_unique<GameObjectData>();
            data->Deserialize(deserializer);
            data->CreateGameObject(scene);
        }
        deserializer.EndArray();
    }
    
    deserializer.EndObject();
    return scene;
}

} // namespace Core
} // namespace Engine
