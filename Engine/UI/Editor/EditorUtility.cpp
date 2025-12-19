#include "EditorUtility.h"
#include "SelectionManager.h"
#include "EditorAPI.h"
#include "EditorWindowManager.h"
#include "HierarchyPanel.h"
#include "ProjectPanel.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Core/Component/Component.h"
#include "../../Core/Component/ComponentSerializer.h"
#include "../../Core/Component/ComponentRegistry.h"
#include "../../Core/Scene/Scene.h"
#include "../../Core/Scene/SceneSerializer.h"
#include "../../Asset/AssetManager.h"
#include "../../Asset/AssetDatabase.h"
#include "../../Asset/PrefabManager.h"
#include "../../Application/Application.h"
#include "../../Core/Log.h"
#include "../../Core/Serialization/JSONSerializer.h"
#include "../../Core/Serialization/JSONDeserializer.h"
#include <imgui.h>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <unordered_set>
#include <map>

namespace Engine {
namespace UI {

void EditorUtility::DisplayProgressBar(const std::string& title, const std::string& info, float progress) {
    // Display progress bar using ImGui
    ImGui::OpenPopup("Progress");
    if (ImGui::BeginPopupModal("Progress", nullptr, 
                                ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
        ImGui::Text("%s", title.c_str());
        ImGui::Text("%s", info.c_str());
        ImGui::ProgressBar(progress, ImVec2(300, 0));
        ImGui::EndPopup();
    }
}

void EditorUtility::ClearProgressBar() {
    ImGui::CloseCurrentPopup();
}

int EditorUtility::DisplayDialog(const std::string& title, const std::string& message,
                                 const std::string& ok, const std::string& cancel) {
    // Simple dialog implementation using ImGui
    // In a full implementation, this would be modal and block execution
    ImGui::OpenPopup(title.c_str());
    
    int result = -1;
    if (ImGui::BeginPopupModal(title.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", message.c_str());
        ImGui::Separator();
        
        if (ImGui::Button(ok.c_str())) {
            result = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(cancel.c_str())) {
            result = 1;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
    
    return result;
}

int EditorUtility::DisplayDialogComplex(const std::string& title, const std::string& message,
                                        const std::string& ok, const std::string& cancel, const std::string& alt) {
    ImGui::OpenPopup(title.c_str());
    
    int result = -1;
    if (ImGui::BeginPopupModal(title.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", message.c_str());
        ImGui::Separator();
        
        if (ImGui::Button(ok.c_str())) {
            result = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(alt.c_str())) {
            result = 1;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(cancel.c_str())) {
            result = 2;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
    
    return result;
}

void EditorUtility::SetDirty(Core::GameObject* obj) {
    if (obj) {
        dirtyObjects_.insert(obj);
        Core::Log::DebugFmt("Marked GameObject '%s' as dirty", obj->GetName().c_str());
    }
}

bool EditorUtility::IsDirty(Core::GameObject* obj) {
    if (!obj) return false;
    return dirtyObjects_.find(obj) != dirtyObjects_.end();
}

void EditorUtility::ClearDirty(Core::GameObject* obj) {
    if (obj) {
        dirtyObjects_.erase(obj);
        dirtyObjectPaths_.erase(obj);
    }
}

void EditorUtility::ClearAllDirty() {
    dirtyObjects_.clear();
    dirtyObjectPaths_.clear();
}

std::vector<Core::GameObject*> EditorUtility::GetDirtyObjects() {
    return std::vector<Core::GameObject*>(dirtyObjects_.begin(), dirtyObjects_.end());
}

void EditorUtility::FocusProjectWindow() {
    // Focus Project panel by finding it in EditorUI
    // Note: This requires access to EditorUI instance
    // For now, we'll use EditorWindowManager if ProjectPanel is registered as a window
    auto& windowManager = EditorWindowManager::GetInstance();
    // ProjectPanel is typically a docked panel, not a separate window
    // In a full implementation, we'd need to access the EditorUI instance
    // and call Focus() on the ProjectPanel
    Core::Log::Info("FocusProjectWindow called - panel focusing requires EditorUI instance access");
}

void EditorUtility::PingObject(EntityID entityId) {
    // Ping object in hierarchy
    SelectionManager::GetInstance().SetSelected(entityId);
    
    // Scroll to object in hierarchy
    // Note: This requires access to HierarchyPanel instance
    // In a full implementation, we'd need to:
    // 1. Get HierarchyPanel instance from EditorUI
    // 2. Call a method like ScrollToEntity(entityId) on it
    // 3. Expand parent nodes to make the object visible
    
    Core::Log::InfoFmt("PingObject called for entity %llu - scrolling requires HierarchyPanel instance access", entityId);
}

void EditorUtility::SelectObject(EntityID entityId) {
    SelectionManager::GetInstance().SetSelected(entityId);
}

std::vector<EntityID> EditorUtility::GetSelectedObjects() {
    return SelectionManager::GetInstance().GetSelectedObjects();
}

void EditorUtility::CopyComponent(EntityID entityId, const std::string& componentType) {
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        Core::Log::Warning("CopyComponent: Invalid GameObject");
        return;
    }
    
    // Get all components from GameObject using EditorAPI
    auto components = EditorAPI::GetGameObjectComponents(entityId);
    
    // Find component by type name
    Component* component = nullptr;
    for (const auto& compInfo : components) {
        if (compInfo.typeName == componentType) {
            component = static_cast<Component*>(compInfo.handle.ptr);
            break;
        }
    }
    
    if (!component) {
        Core::Log::WarningFmt("CopyComponent: Component '%s' not found on GameObject", componentType.c_str());
        return;
    }
    
    // Serialize component to clipboard
    Serialization::JSONSerializer serializer;
    if (Core::ComponentSerializer::SerializeComponent(component, serializer)) {
        componentClipboardType_ = componentType;
        componentClipboardData_ = serializer.GetJSONString();
        Core::Log::InfoFmt("Copied component '%s' to clipboard", componentType.c_str());
    } else {
        Core::Log::WarningFmt("Failed to copy component '%s'", componentType.c_str());
    }
}

bool EditorUtility::PasteComponent(EntityID entityId, const std::string& componentType) {
    if (componentClipboardData_.empty() || componentClipboardType_ != componentType) {
        Core::Log::Warning("PasteComponent: No component data in clipboard or type mismatch");
        return false;
    }
    
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        Core::Log::Warning("PasteComponent: Invalid GameObject");
        return false;
    }
    
    // Deserialize component from clipboard
    Serialization::JSONDeserializer deserializer(componentClipboardData_);
    Component* component = Core::ComponentSerializer::DeserializeComponent(gameObject, componentType, deserializer);
    
    if (component) {
        SetDirty(gameObject);
        Core::Log::InfoFmt("Pasted component '%s' to GameObject '%s'", componentType.c_str(), gameObject->GetName().c_str());
        return true;
    }
    
    Core::Log::WarningFmt("Failed to paste component '%s'", componentType.c_str());
    return false;
}

bool EditorUtility::CreatePrefab(const std::string& path, EntityID entityId) {
    auto* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        return false;
    }
    
    auto prefab = Asset::PrefabManager::GetInstance().CreatePrefab(gameObject);
    if (prefab) {
        return Asset::PrefabManager::GetInstance().SavePrefab(prefab, path);
    }
    
    return false;
}

EntityID EditorUtility::InstantiatePrefab(const std::string& path) {
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return 0;
    }
    
    auto prefab = Asset::PrefabManager::GetInstance().LoadPrefab(path);
    if (prefab) {
        auto* instance = Asset::PrefabManager::GetInstance().InstantiatePrefab(prefab, scene);
        return reinterpret_cast<EntityID>(instance);
    }
    
    return 0;
}

bool EditorUtility::SaveScene() {
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        Core::Log::Error("SaveScene: No active scene");
        return false;
    }
    
    // Use current scene path if available, otherwise prompt for path
    if (currentScenePath_.empty()) {
        Core::Log::Warning("SaveScene: No scene path set, use SaveSceneAs instead");
        return false;
    }
    
    return SaveSceneAs(currentScenePath_);
}

bool EditorUtility::SaveSceneAs(const std::string& path) {
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        Core::Log::Error("SaveSceneAs: No active scene");
        return false;
    }
    
    if (path.empty()) {
        Core::Log::Error("SaveSceneAs: Invalid path");
        return false;
    }
    
    // Save scene using SceneSerializer
    bool success = Core::SceneSerializer::SaveScene(scene, path);
    
    if (success) {
        currentScenePath_ = path;
        ClearAllDirty(); // Clear dirty flags after successful save
        Core::Log::InfoFmt("Scene saved to: %s", path.c_str());
    } else {
        Core::Log::ErrorFmt("Failed to save scene to: %s", path.c_str());
    }
    
    return success;
}

bool EditorUtility::OpenScene(const std::string& path) {
    if (path.empty()) {
        Core::Log::Error("OpenScene: Invalid path");
        return false;
    }
    
    // Load scene using SceneSerializer
    Core::Scene* newScene = Core::SceneSerializer::LoadScene(path);
    
    if (newScene) {
        // Set as active scene
        Application::Get().SetScene(std::unique_ptr<Core::Scene>(newScene));
        
        // Update EditorUI if available
        auto* editorUI = Application::Get().GetEditorUI();
        if (editorUI) {
            editorUI->SetCurrentScene(newScene);
        }
        
        currentScenePath_ = path;
        ClearAllDirty(); // Clear dirty flags after loading
        
        Core::Log::InfoFmt("Scene loaded from: %s", path.c_str());
        return true;
    }
    
    Core::Log::ErrorFmt("Failed to load scene from: %s", path.c_str());
    return false;
}

bool EditorUtility::NewScene() {
    // Create new scene
    auto newScene = std::make_unique<Core::Scene>("New Scene");
    
    // Set as active scene
    Application::Get().SetScene(std::move(newScene));
    
    // Update EditorUI if available
    auto* editorUI = Application::Get().GetEditorUI();
    if (editorUI) {
        editorUI->SetCurrentScene(Application::Get().GetScene());
    }
    
    currentScenePath_.clear(); // New scene has no path yet
    ClearAllDirty(); // Clear dirty flags
    
    Core::Log::Info("New scene created");
    return true;
}

void EditorUtility::SetCurrentScenePath(const std::string& path) {
    currentScenePath_ = path;
}

std::string EditorUtility::GetCurrentScenePath() {
    return currentScenePath_;
}

bool EditorUtility::CompileScripts() {
    // TODO: Implement script compilation
    return true;
}

bool EditorUtility::ReimportAsset(const std::string& assetPath) {
    if (assetPath.empty()) {
        Core::Log::Error("ReimportAsset: Invalid asset path");
        return false;
    }
    
    // Get asset from AssetManager
    auto asset = Asset::AssetManager::GetInstance().LoadAsset(assetPath);
    if (!asset) {
        Core::Log::ErrorFmt("ReimportAsset: Asset not found: %s", assetPath.c_str());
        return false;
    }
    
    // Reimport by reloading the asset
    // In a full implementation, this would:
    // 1. Clear cached asset data
    // 2. Reload from file using appropriate importer
    // 3. Update asset database
    
    Asset::AssetDatabase::GetInstance().Refresh();
    
    // Reload asset
    asset = Asset::AssetManager::GetInstance().LoadAsset(assetPath);
    
    if (asset) {
        Core::Log::InfoFmt("Reimported asset: %s", assetPath.c_str());
        return true;
    }
    
    Core::Log::ErrorFmt("Failed to reimport asset: %s", assetPath.c_str());
    return false;
}

void EditorUtility::ReimportAllAssets() {
    Core::Log::Info("Reimporting all assets...");
    
    // Refresh asset database
    Asset::AssetDatabase::GetInstance().Refresh();
    
    // Get all assets and reimport them
    auto allAssets = Asset::AssetDatabase::GetInstance().GetAllAssets();
    int successCount = 0;
    int failCount = 0;
    
    for (const auto& assetPath : allAssets) {
        if (ReimportAsset(assetPath)) {
            successCount++;
        } else {
            failCount++;
        }
    }
    
    Core::Log::InfoFmt("Reimport complete: %d succeeded, %d failed", successCount, failCount);
}

bool EditorUtility::ExtractAsset(const std::string& assetPath, const std::string& destinationPath) {
    // TODO: Implement asset extraction
    return false;
}

bool EditorUtility::CreateAsset(Asset::Asset* asset, const std::string& path) {
    if (!asset) {
        return false;
    }
    
    asset->SetPath(path);
    Asset::AssetManager::GetInstance().RegisterAsset(std::shared_ptr<Asset::Asset>(asset));
    return true;
}

Asset::Asset* EditorUtility::LoadAssetAtPath(const std::string& path) {
    return Asset::AssetManager::GetInstance().LoadAsset(path).get();
}

std::string EditorUtility::GUIDToAssetPath(const Utils::GUID& guid) {
    return Asset::AssetDatabase::GetInstance().GetPathFromGUID(guid);
}

Utils::GUID EditorUtility::AssetPathToGUID(const std::string& path) {
    return Asset::AssetDatabase::GetInstance().GetGUIDFromPath(path);
}

void EditorUtility::RefreshAssetDatabase() {
    Asset::AssetDatabase::GetInstance().Refresh();
}

std::string EditorUtility::FormatBytes(uint64_t bytes) {
    const char* units[] = { "B", "KB", "MB", "GB", "TB" };
    int unitIndex = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024.0 && unitIndex < 4) {
        size /= 1024.0;
        unitIndex++;
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[unitIndex];
    return oss.str();
}

std::string EditorUtility::FormatTime(double seconds) {
    int hours = static_cast<int>(seconds / 3600);
    int minutes = static_cast<int>((seconds - hours * 3600) / 60);
    int secs = static_cast<int>(seconds - hours * 3600 - minutes * 60);
    int milliseconds = static_cast<int>((seconds - static_cast<int>(seconds)) * 1000);
    
    std::ostringstream oss;
    if (hours > 0) {
        oss << hours << ":";
        oss << std::setfill('0') << std::setw(2) << minutes << ":";
    } else {
        oss << minutes << ":";
    }
    oss << std::setfill('0') << std::setw(2) << secs << ".";
    oss << std::setfill('0') << std::setw(3) << milliseconds;
    
    return oss.str();
}

} // namespace UI
} // namespace Engine
