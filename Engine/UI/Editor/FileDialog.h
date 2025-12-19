#pragma once

#include <string>
#include <vector>
#include <functional>

namespace Engine {
namespace UI {

/**
 * @brief File Dialog Result
 */
struct FileDialogResult {
    bool cancelled = false;
    std::string filePath;
    std::vector<std::string> filePaths; // For multi-select
    
    FileDialogResult() = default;
    FileDialogResult(bool cancelled) : cancelled(cancelled) {}
    FileDialogResult(const std::string& path) : cancelled(false), filePath(path) {}
};

/**
 * @brief File Dialog
 * 
 * Cross-platform file dialog system
 * Similar to Unity's EditorUtility.OpenFilePanel, SaveFilePanel, etc.
 */
class FileDialog {
public:
    /**
     * @brief Show open file dialog
     * @param title Dialog title
     * @param defaultPath Default directory path
     * @param extensionFilter File extension filter (e.g., "Scene files (*.scene)|*.scene|All files (*.*)|*.*")
     * @param multiSelect Allow multiple file selection
     * @return FileDialogResult with selected file(s) or cancelled=true
     */
    static FileDialogResult ShowOpenFileDialog(
        const std::string& title = "Open File",
        const std::string& defaultPath = "",
        const std::string& extensionFilter = "",
        bool multiSelect = false);
    
    /**
     * @brief Show save file dialog
     * @param title Dialog title
     * @param defaultPath Default file path
     * @param defaultName Default file name
     * @param extensionFilter File extension filter
     * @return FileDialogResult with selected file path or cancelled=true
     */
    static FileDialogResult ShowSaveFileDialog(
        const std::string& title = "Save File",
        const std::string& defaultPath = "",
        const std::string& defaultName = "",
        const std::string& extensionFilter = "");
    
    /**
     * @brief Show folder selection dialog
     * @param title Dialog title
     * @param defaultPath Default folder path
     * @return FileDialogResult with selected folder path or cancelled=true
     */
    static FileDialogResult ShowSelectFolderDialog(
        const std::string& title = "Select Folder",
        const std::string& defaultPath = "");
    
    /**
     * @brief Show modal file dialog using ImGui (fallback when native dialogs unavailable)
     */
    static FileDialogResult ShowImGuiFileDialog(
        const std::string& title,
        const std::string& defaultPath,
        const std::string& extensionFilter,
        bool isSaveDialog = false,
        bool multiSelect = false);
    
    /**
     * @brief Parse extension filter string
     * Format: "Description1 (*.ext1)|*.ext1|Description2 (*.ext2)|*.ext2"
     */
    static std::vector<std::pair<std::string, std::string>> ParseExtensionFilter(const std::string& filter);
};

} // namespace UI
} // namespace Engine
