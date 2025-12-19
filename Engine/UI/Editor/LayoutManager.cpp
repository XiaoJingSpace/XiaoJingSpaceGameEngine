#include "LayoutManager.h"
#include "../../Core/Project/ProjectSettings.h"
#include "../../Platform/PlatformManager.h"
#include "../../Core/Log.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

LayoutManager& LayoutManager::GetInstance() {
    static LayoutManager instance;
    return instance;
}

bool LayoutManager::SaveLayout(const std::string& layoutName) {
    std::string layoutsDir = GetLayoutsDirectory();
    
    // Create layouts directory if it doesn't exist
    if (!fs::exists(layoutsDir)) {
        fs::create_directories(layoutsDir);
    }
    
    std::string layoutPath = layoutsDir + "/" + layoutName + ".ini";
    return SaveImGuiLayout(layoutPath);
}

bool LayoutManager::LoadLayout(const std::string& layoutName) {
    std::string layoutsDir = GetLayoutsDirectory();
    std::string layoutPath = layoutsDir + "/" + layoutName + ".ini";
    
    if (!fs::exists(layoutPath)) {
        Core::Log::WarningFmt("Layout file not found: %s", layoutPath.c_str());
        return false;
    }
    
    return LoadImGuiLayout(layoutPath);
}

bool LayoutManager::SaveCurrentLayout() {
    return SaveLayout("default");
}

bool LayoutManager::LoadDefaultLayout() {
    return LoadLayout("default");
}

bool LayoutManager::ExportLayout(const std::string& layoutName, const std::string& filePath) {
    std::string layoutsDir = GetLayoutsDirectory();
    std::string layoutPath = layoutsDir + "/" + layoutName + ".ini";
    
    if (!fs::exists(layoutPath)) {
        return false;
    }
    
    // Copy layout file to export path
    try {
        fs::copy_file(layoutPath, filePath, fs::copy_options::overwrite_existing);
        return true;
    } catch (...) {
        Core::Log::ErrorFmt("Failed to export layout to: %s", filePath.c_str());
        return false;
    }
}

bool LayoutManager::ImportLayout(const std::string& filePath, const std::string& layoutName) {
    if (!fs::exists(filePath)) {
        return false;
    }
    
    std::string layoutsDir = GetLayoutsDirectory();
    if (!fs::exists(layoutsDir)) {
        fs::create_directories(layoutsDir);
    }
    
    std::string layoutPath = layoutsDir + "/" + layoutName + ".ini";
    
    // Copy imported file to layouts directory
    try {
        fs::copy_file(filePath, layoutPath, fs::copy_options::overwrite_existing);
        return true;
    } catch (...) {
        Core::Log::ErrorFmt("Failed to import layout from: %s", filePath.c_str());
        return false;
    }
}

std::vector<std::string> LayoutManager::GetPresetLayouts() const {
    return {
        "Default",
        "2 by 3",
        "4 Split",
        "Tall",
        "Wide"
    };
}

bool LayoutManager::LoadPresetLayout(const std::string& presetName) {
    // Check if preset exists in layouts directory
    std::string layoutsDir = GetLayoutsDirectory();
    std::string presetPath = layoutsDir + "/" + presetName + ".ini";
    
    if (fs::exists(presetPath)) {
        return LoadImGuiLayout(presetPath);
    }
    
    // Create preset layout if it doesn't exist
    std::string presetData = GeneratePresetLayout(presetName);
    if (!presetData.empty()) {
        CreatePresetLayout(presetName, presetData);
        return LoadImGuiLayout(presetPath);
    }
    
    return false;
}

bool LayoutManager::SaveImGuiLayout(const std::string& filePath) {
    ImGuiContext* ctx = ImGui::GetCurrentContext();
    if (!ctx) {
        return false;
    }
    
    // Get ImGui ini data
    size_t iniSize = 0;
    const char* iniData = ImGui::SaveIniSettingsToMemory(&iniSize);
    
    if (!iniData || iniSize == 0) {
        return false;
    }
    
    // Write to file
    std::ofstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("Failed to open layout file for writing: %s", filePath.c_str());
        return false;
    }
    
    file.write(iniData, iniSize);
    file.close();
    
    Core::Log::InfoFmt("Saved layout to: %s", filePath.c_str());
    return true;
}

bool LayoutManager::LoadImGuiLayout(const std::string& filePath) {
    if (!fs::exists(filePath)) {
        Core::Log::WarningFmt("Layout file not found: %s", filePath.c_str());
        return false;
    }
    
    // Read file
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        Core::Log::ErrorFmt("Failed to open layout file for reading: %s", filePath.c_str());
        return false;
    }
    
    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::vector<char> buffer(fileSize);
    file.read(buffer.data(), fileSize);
    file.close();
    
    // Load ImGui layout
    ImGui::LoadIniSettingsFromMemory(buffer.data(), fileSize);
    
    Core::Log::InfoFmt("Loaded layout from: %s", filePath.c_str());
    return true;
}

void LayoutManager::CreatePresetLayout(const std::string& presetName, const std::string& layoutData) {
    std::string layoutsDir = GetLayoutsDirectory();
    if (!fs::exists(layoutsDir)) {
        fs::create_directories(layoutsDir);
    }
    
    std::string presetPath = layoutsDir + "/" + presetName + ".ini";
    
    std::ofstream file(presetPath);
    if (file.is_open()) {
        file << layoutData;
        file.close();
    }
}

std::string LayoutManager::GeneratePresetLayout(const std::string& presetName) {
    // Generate preset layout data based on preset name
    // This is a simplified implementation - full implementation would
    // create proper ImGui layout configurations
    
    if (presetName == "Default") {
        return "[Window][Hierarchy]\nPos=0,0\nSize=300,600\n\n[Window][Inspector]\nPos=1200,0\nSize=300,600\n\n[Window][Scene]\nPos=300,0\nSize=600,400\n\n[Window][Game]\nPos=300,400\nSize=600,200\n\n[Window][Project]\nPos=900,0\nSize=300,600\n\n[Window][Console]\nPos=0,600\nSize=1200,200\n";
    } else if (presetName == "2 by 3") {
        return "[Window][Hierarchy]\nPos=0,0\nSize=400,500\n\n[Window][Inspector]\nPos=800,0\nSize=400,500\n\n[Window][Scene]\nPos=400,0\nSize=400,500\n\n[Window][Game]\nPos=0,500\nSize=400,300\n\n[Window][Project]\nPos=400,500\nSize=400,300\n\n[Window][Console]\nPos=800,500\nSize=400,300\n";
    } else if (presetName == "4 Split") {
        return "[Window][Hierarchy]\nPos=0,0\nSize=600,400\n\n[Window][Inspector]\nPos=600,0\nSize=600,400\n\n[Window][Scene]\nPos=0,400\nSize=600,400\n\n[Window][Game]\nPos=600,400\nSize=600,400\n\n[Window][Project]\nPos=0,0\nSize=300,200\n\n[Window][Console]\nPos=0,200\nSize=300,200\n";
    } else if (presetName == "Tall") {
        return "[Window][Hierarchy]\nPos=0,0\nSize=200,800\n\n[Window][Inspector]\nPos=1000,0\nSize=200,800\n\n[Window][Scene]\nPos=200,0\nSize=400,600\n\n[Window][Game]\nPos=600,0\nSize=400,600\n\n[Window][Project]\nPos=200,600\nSize=400,200\n\n[Window][Console]\nPos=600,600\nSize=400,200\n";
    } else if (presetName == "Wide") {
        return "[Window][Hierarchy]\nPos=0,0\nSize=300,400\n\n[Window][Inspector]\nPos=900,0\nSize=300,400\n\n[Window][Scene]\nPos=300,0\nSize=300,400\n\n[Window][Game]\nPos=600,0\nSize=300,400\n\n[Window][Project]\nPos=0,400\nSize=600,400\n\n[Window][Console]\nPos=600,400\nSize=600,400\n";
    }
    
    return "";
}

bool LayoutManager::DeleteLayout(const std::string& layoutName) {
    std::string layoutsDir = GetLayoutsDirectory();
    std::string layoutPath = layoutsDir + "/" + layoutName + ".ini";
    
    if (fs::exists(layoutPath)) {
        return fs::remove(layoutPath);
    }
    
    return false;
}

std::vector<std::string> LayoutManager::GetAvailableLayouts() const {
    std::vector<std::string> layouts;
    std::string layoutsDir = GetLayoutsDirectory();
    
    if (fs::exists(layoutsDir)) {
        for (const auto& entry : fs::directory_iterator(layoutsDir)) {
            if (entry.is_regular_file() && entry.path().extension() == ".ini") {
                layouts.push_back(entry.path().stem().string());
            }
        }
    }
    
    return layouts;
}

std::string LayoutManager::GetDefaultLayoutPath() const {
    return GetLayoutsDirectory() + "/default.ini";
}

std::string LayoutManager::GetLayoutsDirectory() const {
    auto& projectSettings = Core::Project::ProjectSettings::GetInstance();
    return projectSettings.projectPath + "/Library/Layouts";
}

} // namespace UI
} // namespace Engine
