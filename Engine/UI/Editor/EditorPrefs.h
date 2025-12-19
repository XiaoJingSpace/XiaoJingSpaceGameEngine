#pragma once

#include <string>

namespace Engine {
namespace UI {

/**
 * @brief Editor Preferences
 * 
 * Unity-style editor preferences system
 * Similar to Unity's EditorPrefs class
 */
class EditorPrefs {
public:
    /**
     * @brief Set integer preference
     */
    static void SetInt(const std::string& key, int value);
    
    /**
     * @brief Get integer preference
     */
    static int GetInt(const std::string& key, int defaultValue = 0);
    
    /**
     * @brief Set float preference
     */
    static void SetFloat(const std::string& key, float value);
    
    /**
     * @brief Get float preference
     */
    static float GetFloat(const std::string& key, float defaultValue = 0.0f);
    
    /**
     * @brief Set string preference
     */
    static void SetString(const std::string& key, const std::string& value);
    
    /**
     * @brief Get string preference
     */
    static std::string GetString(const std::string& key, const std::string& defaultValue = "");
    
    /**
     * @brief Set boolean preference
     */
    static void SetBool(const std::string& key, bool value);
    
    /**
     * @brief Get boolean preference
     */
    static bool GetBool(const std::string& key, bool defaultValue = false);
    
    /**
     * @brief Delete preference key
     */
    static void DeleteKey(const std::string& key);
    
    /**
     * @brief Delete all preferences
     */
    static void DeleteAll();
    
    /**
     * @brief Check if key exists
     */
    static bool HasKey(const std::string& key);
    
    /**
     * @brief Save preferences to disk
     */
    static void Save();
    
    /**
     * @brief Load preferences from disk
     */
    static void Load();

private:
    static std::string GetPreferencesPath();
};

} // namespace UI
} // namespace Engine
