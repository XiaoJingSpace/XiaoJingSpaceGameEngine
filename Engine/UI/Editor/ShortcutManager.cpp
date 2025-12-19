#include "ShortcutManager.h"
#include "../../Systems/Input/Input.h"
#include "../../Systems/Input/InputManager.h"
#include "../../Core/Log.h"
#include "../../Core/Project/ProjectSettings.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

ShortcutManager& ShortcutManager::GetInstance() {
    static ShortcutManager instance;
    return instance;
}

void ShortcutManager::RegisterShortcut(const std::string& name,
                                       const std::vector<Input::KeyCode>& keys,
                                       ShortcutCallback callback,
                                       const std::string& description) {
    Shortcut shortcut;
    shortcut.keys = keys;
    shortcut.callback = callback;
    shortcut.description = description;
    shortcut.enabled = true;
    
    shortcuts_[name] = shortcut;
    keyStates_[name] = std::vector<bool>(keys.size(), false);
}

void ShortcutManager::UnregisterShortcut(const std::string& name) {
    shortcuts_.erase(name);
    keyStates_.erase(name);
}

void ShortcutManager::SetShortcutEnabled(const std::string& name, bool enabled) {
    auto it = shortcuts_.find(name);
    if (it != shortcuts_.end()) {
        it->second.enabled = enabled;
    }
}

void ShortcutManager::Update() {
    Input::InputManager::GetInstance().UpdateFromImGui();
    
    for (auto& pair : shortcuts_) {
        const std::string& name = pair.first;
        Shortcut& shortcut = pair.second;
        
        if (!shortcut.enabled || shortcut.keys.empty()) {
            continue;
        }
        
        // Check if all keys are pressed
        bool allPressed = true;
        bool anyJustPressed = false;
        
        for (size_t i = 0; i < shortcut.keys.size(); ++i) {
            Input::KeyCode key = shortcut.keys[i];
            bool isPressed = Input::GetKey(key);
            bool wasPressed = keyStates_[name][i];
            
            if (!isPressed) {
                allPressed = false;
            }
            
            if (isPressed && !wasPressed) {
                anyJustPressed = true;
            }
            
            keyStates_[name][i] = isPressed;
        }
        
        // Execute callback if all keys are pressed and at least one was just pressed
        if (allPressed && anyJustPressed) {
            if (shortcut.callback) {
                shortcut.callback();
            }
        }
    }
}

std::string ShortcutManager::GetShortcutDescription(const std::string& name) const {
    auto it = shortcuts_.find(name);
    if (it != shortcuts_.end()) {
        return it->second.description;
    }
    return "";
}

std::vector<std::string> ShortcutManager::CheckConflicts(const std::string& shortcutName,
                                                         const std::vector<Input::KeyCode>& keys) const {
    std::vector<std::string> conflicts;
    
    for (const auto& pair : shortcuts_) {
        if (pair.first == shortcutName) {
            continue; // Skip self
        }
        
        if (AreKeysEqual(pair.second.keys, keys)) {
            conflicts.push_back(pair.first);
        }
    }
    
    return conflicts;
}

bool ShortcutManager::UpdateShortcut(const std::string& name, const std::vector<Input::KeyCode>& newKeys) {
    auto it = shortcuts_.find(name);
    if (it == shortcuts_.end()) {
        return false;
    }
    
    // Check for conflicts
    std::vector<std::string> conflicts = CheckConflicts(name, newKeys);
    if (!conflicts.empty()) {
        Core::Log::WarningFmt("Shortcut '%s' conflicts with: %s", name.c_str(), conflicts[0].c_str());
        // Still allow update, but warn user
    }
    
    it->second.keys = newKeys;
    keyStates_[name] = std::vector<bool>(newKeys.size(), false);
    
    return true;
}

std::string ShortcutManager::GetShortcutString(const std::string& name) const {
    auto it = shortcuts_.find(name);
    if (it == shortcuts_.end()) {
        return "";
    }
    
    std::stringstream ss;
    for (size_t i = 0; i < it->second.keys.size(); ++i) {
        if (i > 0) {
            ss << "+";
        }
        
        Input::KeyCode key = it->second.keys[i];
        ss << Input::GetKeyName(key);
    }
    
    return ss.str();
}

std::vector<Input::KeyCode> ShortcutManager::ParseShortcutString(const std::string& shortcutString) const {
    std::vector<Input::KeyCode> keys;
    std::istringstream ss(shortcutString);
    std::string token;
    
    while (std::getline(ss, token, '+')) {
        // Trim whitespace
        token.erase(0, token.find_first_not_of(" \t"));
        token.erase(token.find_last_not_of(" \t") + 1);
        
        // Convert string to KeyCode
        // This is a simplified implementation - full implementation would
        // have a proper string-to-KeyCode mapping
        Input::KeyCode key = Input::ParseKeyName(token);
        if (key != Input::KeyCode::Unknown) {
            keys.push_back(key);
        }
    }
    
    return keys;
}

bool ShortcutManager::SaveShortcuts(const std::string& filePath) const {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("Failed to open shortcuts file for writing: %s", filePath.c_str());
        return false;
    }
    
    file << "# Shortcuts Configuration\n";
    file << "# Format: name=key1+key2+key3\n\n";
    
    for (const auto& pair : shortcuts_) {
        file << pair.first << "=" << GetShortcutString(pair.first) << "\n";
    }
    
    file.close();
    Core::Log::InfoFmt("Saved shortcuts to: %s", filePath.c_str());
    return true;
}

bool ShortcutManager::LoadShortcuts(const std::string& filePath) {
    if (!fs::exists(filePath)) {
        Core::Log::WarningFmt("Shortcuts file not found: %s", filePath.c_str());
        return false;
    }
    
    std::ifstream file(filePath);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("Failed to open shortcuts file for reading: %s", filePath.c_str());
        return false;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        // Skip comments and empty lines
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        // Parse line: name=key1+key2+key3
        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            continue;
        }
        
        std::string name = line.substr(0, eqPos);
        std::string shortcutStr = line.substr(eqPos + 1);
        
        // Trim whitespace
        name.erase(0, name.find_first_not_of(" \t"));
        name.erase(name.find_last_not_of(" \t") + 1);
        shortcutStr.erase(0, shortcutStr.find_first_not_of(" \t"));
        shortcutStr.erase(shortcutStr.find_last_not_of(" \t") + 1);
        
        // Parse shortcut string to key codes
        std::vector<Input::KeyCode> keys = ParseShortcutString(shortcutStr);
        
        // Update shortcut if it exists
        auto it = shortcuts_.find(name);
        if (it != shortcuts_.end()) {
            UpdateShortcut(name, keys);
        }
    }
    
    file.close();
    Core::Log::InfoFmt("Loaded shortcuts from: %s", filePath.c_str());
    return true;
}

bool ShortcutManager::ExportShortcuts(const std::string& filePath) const {
    return SaveShortcuts(filePath);
}

bool ShortcutManager::ImportShortcuts(const std::string& filePath) {
    return LoadShortcuts(filePath);
}

void ShortcutManager::ResetToDefaults() {
    shortcuts_.clear();
    keyStates_.clear();
    InitializeDefaults();
}

std::vector<std::string> ShortcutManager::SearchShortcuts(const std::string& query) const {
    std::vector<std::string> results;
    std::string queryLower = query;
    std::transform(queryLower.begin(), queryLower.end(), queryLower.begin(), ::tolower);
    
    for (const auto& pair : shortcuts_) {
        std::string nameLower = pair.first;
        std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
        
        std::string descLower = pair.second.description;
        std::transform(descLower.begin(), descLower.end(), descLower.begin(), ::tolower);
        
        if (nameLower.find(queryLower) != std::string::npos ||
            descLower.find(queryLower) != std::string::npos) {
            results.push_back(pair.first);
        }
    }
    
    return results;
}

bool ShortcutManager::AreKeysEqual(const std::vector<Input::KeyCode>& keys1,
                                   const std::vector<Input::KeyCode>& keys2) const {
    if (keys1.size() != keys2.size()) {
        return false;
    }
    
    // Check if all keys match (order matters)
    for (size_t i = 0; i < keys1.size(); ++i) {
        if (keys1[i] != keys2[i]) {
            return false;
        }
    }
    
    return true;
}

void ShortcutManager::InitializeDefaults() {
    // Register default shortcuts
    // This is a placeholder - full implementation would register all editor shortcuts
    RegisterShortcut("File.New", {Input::KeyCode::LeftControl, Input::KeyCode::N}, 
                     []() { /* TODO: Implement */ }, "New Scene");
    RegisterShortcut("File.Open", {Input::KeyCode::LeftControl, Input::KeyCode::O}, 
                     []() { /* TODO: Implement */ }, "Open Scene");
    RegisterShortcut("File.Save", {Input::KeyCode::LeftControl, Input::KeyCode::S}, 
                     []() { /* TODO: Implement */ }, "Save Scene");
    RegisterShortcut("Edit.Undo", {Input::KeyCode::LeftControl, Input::KeyCode::Z}, 
                     []() { /* TODO: Implement */ }, "Undo");
    RegisterShortcut("Edit.Redo", {Input::KeyCode::LeftControl, Input::KeyCode::Y}, 
                     []() { /* TODO: Implement */ }, "Redo");
    RegisterShortcut("Edit.Duplicate", {Input::KeyCode::LeftControl, Input::KeyCode::D}, 
                     []() { /* TODO: Implement */ }, "Duplicate");
    RegisterShortcut("Edit.Delete", {Input::KeyCode::Delete}, 
                     []() { /* TODO: Implement */ }, "Delete");
}

} // namespace UI
} // namespace Engine
