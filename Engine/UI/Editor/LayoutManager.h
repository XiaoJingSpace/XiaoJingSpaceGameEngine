#pragma once

#include <string>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Layout Manager
 * 
 * Manages editor layout saving and loading
 */
class LayoutManager {
public:
    static LayoutManager& GetInstance();
    
    /**
     * @brief Save current layout
     */
    bool SaveLayout(const std::string& layoutName);
    
    /**
     * @brief Load layout
     */
    bool LoadLayout(const std::string& layoutName);
    
    /**
     * @brief Delete layout
     */
    bool DeleteLayout(const std::string& layoutName);
    
    /**
     * @brief Get available layouts
     */
    std::vector<std::string> GetAvailableLayouts() const;
    
    /**
     * @brief Get default layout path
     */
    std::string GetDefaultLayoutPath() const;
    
    /**
     * @brief Save current layout to default location
     */
    bool SaveCurrentLayout();
    
    /**
     * @brief Load default layout
     */
    bool LoadDefaultLayout();
    
    /**
     * @brief Export layout to file
     */
    bool ExportLayout(const std::string& layoutName, const std::string& filePath);
    
    /**
     * @brief Import layout from file
     */
    bool ImportLayout(const std::string& filePath, const std::string& layoutName);
    
    /**
     * @brief Get preset layouts
     */
    std::vector<std::string> GetPresetLayouts() const;
    
    /**
     * @brief Load preset layout
     */
    bool LoadPresetLayout(const std::string& presetName);

private:
    LayoutManager() = default;
    ~LayoutManager() = default;
    LayoutManager(const LayoutManager&) = delete;
    LayoutManager& operator=(const LayoutManager&) = delete;
    
    std::string GetLayoutsDirectory() const;
    
    /**
     * @brief Save ImGui layout to file
     */
    bool SaveImGuiLayout(const std::string& filePath);
    
    /**
     * @brief Load ImGui layout from file
     */
    bool LoadImGuiLayout(const std::string& filePath);
    
    /**
     * @brief Create preset layout
     */
    void CreatePresetLayout(const std::string& presetName, const std::string& layoutData);
    
    /**
     * @brief Generate preset layout data
     */
    std::string GeneratePresetLayout(const std::string& presetName);
};

} // namespace UI
} // namespace Engine
