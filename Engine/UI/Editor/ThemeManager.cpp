#include "ThemeManager.h"
#include "../../Core/Project/ProjectSettings.h"
#include "../../Core/Log.h"
#include <imgui.h>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

ThemeManager& ThemeManager::GetInstance() {
    static ThemeManager instance;
    return instance;
}

void ThemeManager::Initialize() {
    InitializeDefaults();
    ApplyTheme();
}

void ThemeManager::Shutdown() {
    // Save current theme
    SaveTheme("current");
}

void ThemeManager::SetTheme(ThemeType type) {
    currentTheme_ = type;
    
    if (type == ThemeType::Light) {
        currentThemeData_ = CreateLightTheme();
    } else if (type == ThemeType::Dark) {
        currentThemeData_ = CreateDarkTheme();
    }
    
    ApplyTheme();
}

void ThemeManager::SetCustomTheme(const Theme& theme) {
    currentTheme_ = ThemeType::Custom;
    currentThemeData_ = theme;
    customThemes_[theme.name] = theme;
    ApplyTheme();
}

const ThemeManager::Theme& ThemeManager::GetCurrentThemeData() const {
    return currentThemeData_;
}

std::vector<std::string> ThemeManager::GetAvailableThemes() const {
    std::vector<std::string> themes;
    themes.push_back("Light");
    themes.push_back("Dark");
    
    std::string themesDir = GetThemesDirectory();
    if (fs::exists(themesDir)) {
        for (const auto& entry : fs::directory_iterator(themesDir)) {
            if (entry.is_regular_file() && entry.path().extension() == ".json") {
                themes.push_back(entry.path().stem().string());
            }
        }
    }
    
    return themes;
}

bool ThemeManager::LoadTheme(const std::string& themeName) {
    if (themeName == "Light") {
        SetTheme(ThemeType::Light);
        return true;
    } else if (themeName == "Dark") {
        SetTheme(ThemeType::Dark);
        return true;
    }
    
    // Load custom theme
    std::string themesDir = GetThemesDirectory();
    std::string themePath = themesDir + "/" + themeName + ".json";
    
    if (!fs::exists(themePath)) {
        Core::Log::WarningFmt("Theme file not found: %s", themePath.c_str());
        return false;
    }
    
    Theme theme;
    if (LoadThemeFromJSON(themePath, theme)) {
        SetCustomTheme(theme);
        return true;
    }
    
    return false;
}

bool ThemeManager::SaveTheme(const std::string& themeName) {
    std::string themesDir = GetThemesDirectory();
    if (!fs::exists(themesDir)) {
        fs::create_directories(themesDir);
    }
    
    std::string themePath = themesDir + "/" + themeName + ".json";
    return SaveThemeToJSON(themePath, currentThemeData_);
}

bool ThemeManager::DeleteTheme(const std::string& themeName) {
    std::string themesDir = GetThemesDirectory();
    std::string themePath = themesDir + "/" + themeName + ".json";
    
    if (fs::exists(themePath)) {
        return fs::remove(themePath);
    }
    
    return false;
}

bool ThemeManager::ExportTheme(const std::string& themeName, const std::string& filePath) {
    std::string themesDir = GetThemesDirectory();
    std::string themePath = themesDir + "/" + themeName + ".json";
    
    if (!fs::exists(themePath)) {
        return false;
    }
    
    try {
        fs::copy_file(themePath, filePath, fs::copy_options::overwrite_existing);
        return true;
    } catch (...) {
        Core::Log::ErrorFmt("Failed to export theme to: %s", filePath.c_str());
        return false;
    }
}

bool ThemeManager::ImportTheme(const std::string& filePath, const std::string& themeName) {
    if (!fs::exists(filePath)) {
        return false;
    }
    
    Theme theme;
    if (!LoadThemeFromJSON(filePath, theme)) {
        return false;
    }
    
    theme.name = themeName;
    
    std::string themesDir = GetThemesDirectory();
    if (!fs::exists(themesDir)) {
        fs::create_directories(themesDir);
    }
    
    std::string themePath = themesDir + "/" + themeName + ".json";
    return SaveThemeToJSON(themePath, theme);
}

void ThemeManager::ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style = currentThemeData_.style;
    
    // Apply colors
    for (const auto& pair : currentThemeData_.colors) {
        style.Colors[pair.first] = pair.second;
    }
}

ImVec4 ThemeManager::GetColor(ImGuiCol colorIndex) const {
    return currentThemeData_.colors.at(colorIndex);
}

void ThemeManager::SetColor(ImGuiCol colorIndex, const ImVec4& color) {
    currentThemeData_.colors[colorIndex] = color;
    ApplyTheme();
}

void ThemeManager::ResetToDefault() {
    SetTheme(ThemeType::Dark);
}

void ThemeManager::InitializeDefaults() {
    currentThemeData_ = CreateDarkTheme();
}

ThemeManager::Theme ThemeManager::CreateLightTheme() {
    Theme theme;
    theme.name = "Light";
    theme.type = ThemeType::Light;
    
    ImGui::StyleColorsLight(&theme.style);
    
    // Store all colors
    for (int i = 0; i < ImGuiCol_COUNT; ++i) {
        theme.colors[static_cast<ImGuiCol>(i)] = theme.style.Colors[i];
    }
    
    return theme;
}

ThemeManager::Theme ThemeManager::CreateDarkTheme() {
    Theme theme;
    theme.name = "Dark";
    theme.type = ThemeType::Dark;
    
    ImGui::StyleColorsDark(&theme.style);
    
    // Store all colors
    for (int i = 0; i < ImGuiCol_COUNT; ++i) {
        theme.colors[static_cast<ImGuiCol>(i)] = theme.style.Colors[i];
    }
    
    return theme;
}

std::string ThemeManager::GetThemesDirectory() const {
    auto& projectSettings = Core::Project::ProjectSettings::GetInstance();
    return projectSettings.projectPath + "/Library/Themes";
}

bool ThemeManager::LoadThemeFromJSON(const std::string& filePath, Theme& theme) {
    // Simplified JSON parsing - full implementation would use a proper JSON library
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    
    // TODO: Implement proper JSON parsing
    // For now, just return false
    file.close();
    return false;
}

bool ThemeManager::SaveThemeToJSON(const std::string& filePath, const Theme& theme) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    
    // Simplified JSON writing - full implementation would use a proper JSON library
    file << "{\n";
    file << "  \"name\": \"" << theme.name << "\",\n";
    file << "  \"type\": " << static_cast<int>(theme.type) << ",\n";
    file << "  \"colors\": {\n";
    
    bool first = true;
    for (const auto& pair : theme.colors) {
        if (!first) file << ",\n";
        file << "    \"" << pair.first << "\": [" 
             << pair.second.x << ", " << pair.second.y << ", " 
             << pair.second.z << ", " << pair.second.w << "]";
        first = false;
    }
    
    file << "\n  }\n";
    file << "}\n";
    
    file.close();
    return true;
}

} // namespace UI
} // namespace Engine
