#include "ScriptableObjectEditor.h"
#include "../EditorUtility.h"
#include "../PropertyEditor.h"
#include "../SerializedObject.h"
#include "../../Core/ScriptableObject/ScriptableObject.h"
#include "../../Core/Log.h"
#include "../../Asset/AssetManager.h"
#include "../../Asset/AssetDatabase.h"
#include <imgui.h>
#include <cstring>
#include <unordered_map>
#include <functional>
#include <vector>

namespace Engine {
namespace UI {

// Static registry storage
std::unordered_map<std::string, ScriptableObjectCreationMenu::TypeInfo> ScriptableObjectCreationMenu::registeredTypes_;

ScriptableObjectEditor::ScriptableObjectEditor() {
    SetTitle("ScriptableObject Editor");
    SetSize(600, 500);
}

void ScriptableObjectEditor::OnEnable() {
    LoadObject();
    hasChanges_ = false;
}

void ScriptableObjectEditor::OnDisable() {
    if (hasChanges_) {
        SaveObject();
    }
}

void ScriptableObjectEditor::SetScriptableObject(Core::ScriptableObject* obj) {
    scriptableObject_ = obj;
    LoadObject();
}

void ScriptableObjectEditor::LoadObject() {
    if (!scriptableObject_) {
        return;
    }
    
    // Object is already loaded
    hasChanges_ = false;
}

void ScriptableObjectEditor::SaveObject() {
    if (!scriptableObject_) {
        return;
    }
    
    // Save ScriptableObject asset
    if (!scriptableObject_->GetPath().empty()) {
        // Use EditorUtility to save asset
        EditorUtility::CreateAsset(
            reinterpret_cast<Asset::Asset*>(scriptableObject_),
            scriptableObject_->GetPath()
        );
        
        Core::Log::InfoFmt("Saved ScriptableObject: %s", scriptableObject_->GetPath().c_str());
    }
    
    hasChanges_ = false;
}

void ScriptableObjectEditor::OnGUI() {
    if (!scriptableObject_) {
        ImGui::Text("No ScriptableObject selected");
        return;
    }
    
    // Object name
    char nameBuffer[256];
    strncpy_s(nameBuffer, sizeof(nameBuffer), scriptableObject_->GetName().c_str(), _TRUNCATE);
    if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer))) {
        scriptableObject_->SetName(nameBuffer);
        hasChanges_ = true;
    }
    
    ImGui::Separator();
    
    // Object properties using SerializedObject
    SerializedObject serializedObject(scriptableObject_);
    
    // Render properties
    auto properties = serializedObject.GetProperties();
    for (auto& prop : properties) {
        // Use PropertyEditor to render property
        // For now, show basic property info
        ImGui::Text("%s: %s", prop.GetName().c_str(), 
                   prop.GetPropertyType() == SerializedProperty::PropertyType::String 
                   ? prop.GetStringValue().c_str() : "N/A");
    }
    
    ImGui::Separator();
    
    // Buttons
    if (hasChanges_) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "* Unsaved changes");
        ImGui::SameLine();
    }
    
    if (ImGui::Button("Save", ImVec2(100, 0))) {
        SaveObject();
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Revert")) {
        LoadObject();
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Close")) {
        if (hasChanges_) {
            SaveObject();
        }
        Close();
    }
}

void ScriptableObjectCreationMenu::ShowMenu() {
    // Show menu for creating ScriptableObject assets
    // This would be called from a menu item
    // For now, it's a placeholder
}

bool ScriptableObjectCreationMenu::CreateAsset(Core::ScriptableObject* obj, const std::string& path) {
    if (!obj) {
        return false;
    }
    
    obj->SetPath(path);
    
    // Register with AssetManager
    Asset::AssetManager::GetInstance().RegisterAsset(
        std::shared_ptr<Asset::Asset>(reinterpret_cast<Asset::Asset*>(obj))
    );
    
    // Register with AssetDatabase
    Asset::AssetDatabase::GetInstance().RegisterAsset(
        path, obj->GetGUID(), "ScriptableObject"
    );
    
    Core::Log::InfoFmt("Created ScriptableObject asset: %s", path.c_str());
    return true;
}

std::vector<std::string> ScriptableObjectCreationMenu::GetRegisteredTypes() {
    std::vector<std::string> types;
    for (const auto& pair : registeredTypes_) {
        types.push_back(pair.second.menuPath);
    }
    return types;
}

} // namespace UI
} // namespace Engine
