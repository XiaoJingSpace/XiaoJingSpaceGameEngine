#pragma once

#include "../Core/GameObject/GameObject.h"
#include "../Core/Transform/Transform.h"
#include "../Core/Math/Math.h"
#include <string>

#ifdef _WIN32
    #define ENGINE_API __declspec(dllexport)
#else
    #define ENGINE_API __attribute__((visibility("default")))
#endif

// Forward declarations for C# types
struct Vector3 {
    double x, y, z;
};

struct Quaternion {
    double x, y, z, w;
};

extern "C" {

// Object bindings
ENGINE_API const char* Object_GetName(void* objPtr);
ENGINE_API void Object_SetName(void* objPtr, const char* name);
ENGINE_API void* Object_FindObjectOfType(const char* typeName);
ENGINE_API void** Object_FindObjectsOfType(const char* typeName, int* count);
ENGINE_API void Object_Destroy(void* objPtr, float t);
ENGINE_API void Object_DestroyImmediate(void* objPtr);
ENGINE_API void Object_DontDestroyOnLoad(void* targetPtr);
ENGINE_API void* Object_Instantiate(void* originalPtr);
ENGINE_API void* Object_InstantiateWithTransform(void* originalPtr, Vector3* position, Quaternion* rotation);

// GameObject bindings
ENGINE_API void* GameObject_CreatePrimitive(int primitiveType);
ENGINE_API void* GameObject_Create(const char* name);
ENGINE_API void GameObject_SetActive(void* gameObjectPtr, bool value);
ENGINE_API void* GameObject_GetComponent(void* gameObjectPtr, const char* typeName);
ENGINE_API void** GameObject_GetComponents(void* gameObjectPtr, const char* typeName, int* count);
ENGINE_API void* GameObject_AddComponent(void* gameObjectPtr, const char* typeName);
ENGINE_API void* GameObject_Find(const char* name);
ENGINE_API void* GameObject_FindGameObjectWithTag(const char* tag);
ENGINE_API void** GameObject_FindGameObjectsWithTag(const char* tag, int* count);
ENGINE_API void* GameObject_FromNativePtr(void* ptr);

// Transform bindings
ENGINE_API Vector3 Transform_GetPosition(void* transformPtr);
ENGINE_API void Transform_SetPosition(void* transformPtr, Vector3* position);
ENGINE_API Vector3 Transform_GetLocalPosition(void* transformPtr);
ENGINE_API void Transform_SetLocalPosition(void* transformPtr, Vector3* position);
ENGINE_API Vector3 Transform_GetEulerAngles(void* transformPtr);
ENGINE_API void Transform_SetEulerAngles(void* transformPtr, Vector3* eulerAngles);
ENGINE_API Vector3 Transform_GetLocalEulerAngles(void* transformPtr);
ENGINE_API void Transform_SetLocalEulerAngles(void* transformPtr, Vector3* eulerAngles);
ENGINE_API Quaternion Transform_GetRotation(void* transformPtr);
ENGINE_API void Transform_SetRotation(void* transformPtr, Quaternion* rotation);
ENGINE_API Quaternion Transform_GetLocalRotation(void* transformPtr);
ENGINE_API void Transform_SetLocalRotation(void* transformPtr, Quaternion* rotation);
ENGINE_API Vector3 Transform_GetLocalScale(void* transformPtr);
ENGINE_API void Transform_SetLocalScale(void* transformPtr, Vector3* scale);
ENGINE_API void* Transform_GetParent(void* transformPtr);
ENGINE_API void Transform_SetParent(void* transformPtr, void* parentPtr, bool worldPositionStays);
ENGINE_API int Transform_GetChildCount(void* transformPtr);
ENGINE_API void* Transform_GetChild(void* transformPtr, int index);
ENGINE_API void* Transform_Find(void* transformPtr, const char* name);
ENGINE_API Vector3 Transform_GetForward(void* transformPtr);
ENGINE_API Vector3 Transform_GetRight(void* transformPtr);
ENGINE_API Vector3 Transform_GetUp(void* transformPtr);
ENGINE_API void Transform_Translate(void* transformPtr, Vector3* translation, bool localSpace);
ENGINE_API void Transform_Rotate(void* transformPtr, Vector3* eulerAngles, bool localSpace);
ENGINE_API void Transform_RotateAround(void* transformPtr, Vector3* point, Vector3* axis, float angle);
ENGINE_API void Transform_LookAt(void* transformPtr, void* targetPtr, Vector3* worldUp);
ENGINE_API void Transform_LookAtPosition(void* transformPtr, Vector3* worldPosition, Vector3* worldUp);

// Component bindings
ENGINE_API void* Component_GetNativePtr(void* componentPtr);

} // extern "C"
