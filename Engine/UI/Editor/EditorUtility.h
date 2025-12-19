#pragma once

#include "../../Core/Utils/GUID.h"
#include <string>
#include <vector>
#include <functional>

namespace Engine {
namespace UI {

/**
 * @brief Editor Utility
 * 
 * Unity-style editor utility functions
 * Similar to Unity's EditorUtility class
 */
class EditorUtility {
public:
    /**
     * @brief Display a progress bar
     */
    static void DisplayProgressBar(const std::string& title, const std::string& info, float progress);
    
    /**
     * @brief Clear progress bar
     */
    static void ClearProgressBar();
    
    /**
     * @brief Display a dialog
     */
    static int DisplayDialog(const std::string& title, const std::string& message, 
                            const std::string& ok = "OK", 
                            const std::string& cancel = "Cancel");
    
    /**
     * @brief Display a dialog with three buttons
     */
    static int DisplayDialogComplex(const std::string& title, const std::string& message,
                                    const std::string& ok, const std::string& cancel, const std::string& alt);
    
    /**
     * @brief Set object dirty (mark for save)
     */
    static void SetDirty(class Core::GameObject* obj);
    
    /**
     * @brief Check if object is dirty
     */
    static bool IsDirty(class Core::GameObject* obj);
    
    /**
     * @brief Clear dirty flag for object
     */
    static void ClearDirty(class Core::GameObject* obj);
    
    /**
     * @brief Clear all dirty flags
     */
    static void ClearAllDirty();
    
    /**
     * @brief Get all dirty objects
     */
    static std::vector<class Core::GameObject*> GetDirtyObjects();
    
    /**
     * @brief Focus project window
     */
    static void FocusProjectWindow();
    
    /**
     * @brief Ping an object in the hierarchy
     */
    static void PingObject(EntityID entityId);
    
    /**
     * @brief Select an object
     */
    static void SelectObject(EntityID entityId);
    
    /**
     * @brief Get selected objects
     */
    static std::vector<EntityID> GetSelectedObjects();
    
    /**
     * @brief Copy component to clipboard
     */
    static void CopyComponent(EntityID entityId, const std::string& componentType);
    
    /**
     * @brief Paste component from clipboard
     */
    static bool PasteComponent(EntityID entityId, const std::string& componentType);
    
    /**
     * @brief Create a prefab from GameObject
     */
    static bool CreatePrefab(const std::string& path, EntityID entityId);
    
    /**
     * @brief Instantiate prefab
     */
    static EntityID InstantiatePrefab(const std::string& path);
    
    /**
     * @brief Save scene
     */
    static bool SaveScene();
    
    /**
     * @brief Save scene as
     */
    static bool SaveSceneAs(const std::string& path);
    
    /**
     * @brief Open scene
     */
    static bool OpenScene(const std::string& path);
    
    /**
     * @brief New scene
     */
    static bool NewScene();
    
    /**
     * @brief Compile scripts
     */
    static bool CompileScripts();
    
    /**
     * @brief Reimport asset
     */
    static bool ReimportAsset(const std::string& assetPath);
    
    /**
     * @brief Reimport all assets
     */
    static void ReimportAllAssets();
    
    /**
     * @brief Extract asset
     */
    static bool ExtractAsset(const std::string& assetPath, const std::string& destinationPath);
    
    /**
     * @brief Create asset
     */
    static bool CreateAsset(class Asset::Asset* asset, const std::string& path);
    
    /**
     * @brief Load asset at path
     */
    static class Asset::Asset* LoadAssetAtPath(const std::string& path);
    
    /**
     * @brief Get asset path from GUID
     */
    static std::string GUIDToAssetPath(const Utils::GUID& guid);
    
    /**
     * @brief Get GUID from asset path
     */
    static Utils::GUID AssetPathToGUID(const std::string& path);
    
    /**
     * @brief Refresh asset database
     */
    static void RefreshAssetDatabase();
    
    /**
     * @brief Format bytes to human readable string
     */
    static std::string FormatBytes(uint64_t bytes);
    
    /**
     * @brief Format time to human readable string
     */
    static std::string FormatTime(double seconds);
    
    /**
     * @brief Set current scene path
     */
    static void SetCurrentScenePath(const std::string& path);
    
    /**
     * @brief Get current scene path
     */
    static std::string GetCurrentScenePath();
};

} // namespace UI
} // namespace Engine
