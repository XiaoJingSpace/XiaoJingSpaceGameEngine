#pragma once

#include "../../Systems/Input/Input.h"
#include <functional>
#include <string>
#include <map>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Shortcut Manager
 * 
 * Manages keyboard shortcuts
 */
class ShortcutManager {
public:
    using ShortcutCallback = std::function<void()>;
    
    struct Shortcut {
        std::vector<Input::KeyCode> keys;
        ShortcutCallback callback;
        std::string description;
        bool enabled = true;
    };
    
    static ShortcutManager& GetInstance();
    
    /**
     * @brief Register shortcut
     */
    void RegisterShortcut(const std::string& name, 
                         const std::vector<Input::KeyCode>& keys,
                         ShortcutCallback callback,
                         const std::string& description = "");
    
    /**
     * @brief Unregister shortcut
     */
    void UnregisterShortcut(const std::string& name);
    
    /**
     * @brief Enable/disable shortcut
     */
    void SetShortcutEnabled(const std::string& name, bool enabled);
    
    /**
     * @brief Update shortcuts (call every frame)
     */
    void Update();
    
    /**
     * @brief Get shortcut description
     */
    std::string GetShortcutDescription(const std::string& name) const;
    
    /**
     * @brief Get all shortcuts
     */
    std::map<std::string, Shortcut> GetAllShortcuts() const { return shortcuts_; }
    
    /**
     * @brief Check for shortcut conflicts
     */
    std::vector<std::string> CheckConflicts(const std::string& shortcutName, 
                                           const std::vector<Input::KeyCode>& keys) const;
    
    /**
     * @brief Update shortcut keys
     */
    bool UpdateShortcut(const std::string& name, const std::vector<Input::KeyCode>& newKeys);
    
    /**
     * @brief Get shortcut keys as string
     */
    std::string GetShortcutString(const std::string& name) const;
    
    /**
     * @brief Parse shortcut string to key codes
     */
    std::vector<Input::KeyCode> ParseShortcutString(const std::string& shortcutString) const;
    
    /**
     * @brief Save shortcuts to file
     */
    bool SaveShortcuts(const std::string& filePath) const;
    
    /**
     * @brief Load shortcuts from file
     */
    bool LoadShortcuts(const std::string& filePath);
    
    /**
     * @brief Export shortcuts to file
     */
    bool ExportShortcuts(const std::string& filePath) const;
    
    /**
     * @brief Import shortcuts from file
     */
    bool ImportShortcuts(const std::string& filePath);
    
    /**
     * @brief Reset shortcuts to defaults
     */
    void ResetToDefaults();
    
    /**
     * @brief Search shortcuts by name or description
     */
    std::vector<std::string> SearchShortcuts(const std::string& query) const;

private:
    ShortcutManager() = default;
    ~ShortcutManager() = default;
    ShortcutManager(const ShortcutManager&) = delete;
    ShortcutManager& operator=(const ShortcutManager&) = delete;
    
    std::map<std::string, Shortcut> shortcuts_;
    std::map<std::string, std::vector<bool>> keyStates_;  // Track key states for each shortcut
    
    /**
     * @brief Check if two key combinations are equal
     */
    bool AreKeysEqual(const std::vector<Input::KeyCode>& keys1, 
                     const std::vector<Input::KeyCode>& keys2) const;
    
    /**
     * @brief Initialize default shortcuts
     */
    void InitializeDefaults();
};

} // namespace UI
} // namespace Engine
