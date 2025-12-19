#pragma once

#include <string>
#include <vector>
#include <map>
#include <imgui.h>

namespace Engine {
namespace UI {

/**
 * @brief Theme Manager
 * 
 * Manages editor themes (Light/Dark/Custom)
 */
class ThemeManager {
public:
    enum class ThemeType {
        Light,
        Dark,
        Custom
    };
    
    struct Theme {
        std::string name;
        ThemeType type;
        ImGuiStyle style;
        std::map<ImGuiCol, ImVec4> colors;
    };
    
    static ThemeManager& GetInstance();
    
    /**
     * @brief Initialize theme manager
     */
    void Initialize();
    
    /**
     * @brief Shutdown and save current theme
     */
    void Shutdown();
    
    /**
     * @brief Set current theme
     */
    void SetTheme(ThemeType type);
    
    /**
     * @brief Set custom theme
     */
    void SetCustomTheme(const Theme& theme);
    
    /**
     * @brief Get current theme type
     */
    ThemeType GetCurrentTheme() const { return currentTheme_; }
    
    /**
     * @brief Get current theme
     */
    const Theme& GetCurrentThemeData() const;
    
    /**
     * @brief Get available themes
     */
    std::vector<std::string> GetAvailableThemes() const;
    
    /**
     * @brief Load theme from file
     */
    bool LoadTheme(const std::string& themeName);
    
    /**
     * @brief Save current theme to file
     */
    bool SaveTheme(const std::string& themeName);
    
    /**
     * @brief Delete theme
     */
    bool DeleteTheme(const std::string& themeName);
    
    /**
     * @brief Export theme to file
     */
    bool ExportTheme(const std::string& themeName, const std::string& filePath);
    
    /**
     * @brief Import theme from file
     */
    bool ImportTheme(const std::string& filePath, const std::string& themeName);
    
    /**
     * @brief Apply theme to ImGui
     */
    void ApplyTheme();
    
    /**
     * @brief Get theme color
     */
    ImVec4 GetColor(ImGuiCol colorIndex) const;
    
    /**
     * @brief Set theme color
     */
    void SetColor(ImGuiCol colorIndex, const ImVec4& color);
    
    /**
     * @brief Reset to default theme
     */
    void ResetToDefault();

private:
    ThemeManager() = default;
    ~ThemeManager() = default;
    ThemeManager(const ThemeManager&) = delete;
    ThemeManager& operator=(const ThemeManager&) = delete;
    
    ThemeType currentTheme_ = ThemeType::Dark;
    Theme currentThemeData_;
    std::map<std::string, Theme> customThemes_;
    
    /**
     * @brief Initialize default themes
     */
    void InitializeDefaults();
    
    /**
     * @brief Create light theme
     */
    Theme CreateLightTheme();
    
    /**
     * @brief Create dark theme
     */
    Theme CreateDarkTheme();
    
    /**
     * @brief Get themes directory
     */
    std::string GetThemesDirectory() const;
    
    /**
     * @brief Load theme from JSON
     */
    bool LoadThemeFromJSON(const std::string& filePath, Theme& theme);
    
    /**
     * @brief Save theme to JSON
     */
    bool SaveThemeToJSON(const std::string& filePath, const Theme& theme);
};

} // namespace UI
} // namespace Engine
