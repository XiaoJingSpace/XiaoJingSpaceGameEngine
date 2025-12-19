#pragma once

#include "../EditorWindow.h"
#include "../../Core/ScriptableObject/ScriptableObject.h"
#include <string>
#include <memory>

namespace Engine {
namespace UI {

/**
 * @brief ScriptableObject Editor
 * 
 * Editor for ScriptableObject assets
 * Similar to Unity's ScriptableObject editor
 */
class ScriptableObjectEditor : public EditorWindow {
public:
    ScriptableObjectEditor();
    ~ScriptableObjectEditor() override = default;
    
    /**
     * @brief Set ScriptableObject to edit
     */
    void SetScriptableObject(Core::ScriptableObject* obj);
    
    /**
     * @brief Get ScriptableObject being edited
     */
    Core::ScriptableObject* GetScriptableObject() const { return scriptableObject_; }

protected:
    void OnGUI() override;
    void OnEnable() override;
    void OnDisable() override;

private:
    Core::ScriptableObject* scriptableObject_ = nullptr;
    bool hasChanges_ = false;
    
    void LoadObject();
    void SaveObject();
};

/**
 * @brief ScriptableObject Creation Menu
 * 
 * Provides menu for creating ScriptableObject assets
 */
class ScriptableObjectCreationMenu {
public:
    /**
     * @brief Register ScriptableObject type for creation menu
     */
    template<typename T>
    static void RegisterType(const std::string& menuPath, const std::string& defaultName);
    
    /**
     * @brief Show creation menu
     */
    static void ShowMenu();
    
    /**
     * @brief Create ScriptableObject asset
     */
    static bool CreateAsset(Core::ScriptableObject* obj, const std::string& path);
    
    /**
     * @brief Get registered ScriptableObject types
     */
    static std::vector<std::string> GetRegisteredTypes();

private:
    struct TypeInfo {
        std::string menuPath;
        std::string defaultName;
        std::function<Core::ScriptableObject*()> createFunc;
    };
    
    static std::unordered_map<std::string, TypeInfo> registeredTypes_;
};

// Template implementation
template<typename T>
void ScriptableObjectCreationMenu::RegisterType(const std::string& menuPath, const std::string& defaultName) {
    TypeInfo info;
    info.menuPath = menuPath;
    info.defaultName = defaultName;
    info.createFunc = []() -> Core::ScriptableObject* {
        return new T();
    };
    registeredTypes_[typeid(T).name()] = info;
}

} // namespace UI
} // namespace Engine
