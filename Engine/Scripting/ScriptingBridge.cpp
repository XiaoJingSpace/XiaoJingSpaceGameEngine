#include "ScriptingBridge.h"
#include "MonoRuntime.h"
#include "DotNetRuntime.h"
#include "../../Core/Log.h"

namespace Engine {

void ScriptingBridge::InitializeComponents() {
    // Call C# LifecycleScheduler.InitializeComponents() via MonoRuntime or DotNetRuntime
    if (Scripting::MonoRuntime::IsInitialized()) {
        Scripting::MonoRuntime::CallStaticMethod("Engine", "LifecycleScheduler", "InitializeComponents");
    } else if (Scripting::DotNetRuntime::IsInitialized()) {
        Scripting::DotNetRuntime::CallLifecycleMethod("InitializeComponents");
    }
}

void ScriptingBridge::StartComponents() {
    if (Scripting::MonoRuntime::IsInitialized()) {
        Scripting::MonoRuntime::CallStaticMethod("Engine", "LifecycleScheduler", "StartComponents");
    } else if (Scripting::DotNetRuntime::IsInitialized()) {
        Scripting::DotNetRuntime::CallLifecycleMethod("StartComponents");
    }
}

void ScriptingBridge::FixedUpdateComponents() {
    if (Scripting::MonoRuntime::IsInitialized()) {
        Scripting::MonoRuntime::CallStaticMethod("Engine", "LifecycleScheduler", "FixedUpdateComponents");
    } else if (Scripting::DotNetRuntime::IsInitialized()) {
        Scripting::DotNetRuntime::CallLifecycleMethod("FixedUpdateComponents");
    }
}

void ScriptingBridge::UpdateComponents() {
    if (Scripting::MonoRuntime::IsInitialized()) {
        Scripting::MonoRuntime::CallStaticMethod("Engine", "LifecycleScheduler", "UpdateComponents");
    } else if (Scripting::DotNetRuntime::IsInitialized()) {
        Scripting::DotNetRuntime::CallLifecycleMethod("UpdateComponents");
    }
}

void ScriptingBridge::LateUpdateComponents() {
    if (Scripting::MonoRuntime::IsInitialized()) {
        Scripting::MonoRuntime::CallStaticMethod("Engine", "LifecycleScheduler", "LateUpdateComponents");
    } else if (Scripting::DotNetRuntime::IsInitialized()) {
        Scripting::DotNetRuntime::CallLifecycleMethod("LateUpdateComponents");
    }
}

void ScriptingBridge::OnGUIComponents() {
    if (Scripting::MonoRuntime::IsInitialized()) {
        Scripting::MonoRuntime::CallStaticMethod("Engine", "LifecycleScheduler", "OnGUIComponents");
    } else if (Scripting::DotNetRuntime::IsInitialized()) {
        Scripting::DotNetRuntime::CallLifecycleMethod("OnGUIComponents");
    }
}

void ScriptingBridge::DestroyComponents() {
    if (Scripting::MonoRuntime::IsInitialized()) {
        Scripting::MonoRuntime::CallStaticMethod("Engine", "LifecycleScheduler", "DestroyComponents");
    } else if (Scripting::DotNetRuntime::IsInitialized()) {
        Scripting::DotNetRuntime::CallLifecycleMethod("DestroyComponents");
    }
}

void ScriptingBridge::UpdateTime(float deltaTime, float realtimeSinceStartup) {
    // Call C# Time.UpdateNative() via MonoRuntime or DotNetRuntime
    if (Scripting::MonoRuntime::IsInitialized()) {
        // For Mono, we need to box the float values
        // This is a simplified version - full implementation would need proper boxing
        Scripting::MonoRuntime::CallStaticMethod("Engine", "ScriptingExports", "TimeUpdate", nullptr);
    } else if (Scripting::DotNetRuntime::IsInitialized()) {
        Scripting::DotNetRuntime::UpdateTime(deltaTime, realtimeSinceStartup);
    }
}

bool ScriptingBridge::IsMonoBehaviourDestroyed(void* componentPtr) {
    if (!componentPtr) {
        return true; // Null pointer is considered destroyed
    }
    
    // Use MonoRuntime or DotNetRuntime to check
    // Note: Full Mono integration would require proper parameter marshalling
    // For now, use DotNetRuntime which handles P/Invoke properly
    if (Scripting::DotNetRuntime::IsInitialized()) {
        return Scripting::DotNetRuntime::IsMonoBehaviourDestroyed(componentPtr);
    }
    
    // Fallback: Cast to Component pointer
    Component* component = reinterpret_cast<Component*>(componentPtr);
    if (component) {
        return component->IsDestroyed();
    }
    
    return true;
}

} // namespace Engine

// Platform-specific export declarations
#ifdef _WIN32
    #define ENGINE_API __declspec(dllexport)
#else
    #define ENGINE_API __attribute__((visibility("default")))
#endif

// C-style exported functions for P/Invoke
extern "C" {

ENGINE_API bool MonoBehaviour_IsDestroyed(void* componentPtr) {
    return Engine::ScriptingBridge::IsMonoBehaviourDestroyed(componentPtr);
}

ENGINE_API void Time_Update(float deltaTime, float realtimeSinceStartup) {
    Engine::ScriptingBridge::UpdateTime(deltaTime, realtimeSinceStartup);
}

} // extern "C"
