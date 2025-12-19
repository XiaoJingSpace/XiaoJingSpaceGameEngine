#pragma once

#include <string>

namespace Engine {
namespace UI {

/**
 * @brief File Operations Utility
 * 
 * Provides file operations for editor
 */
class FileOperations {
public:
    /**
     * @brief Create new file
     */
    static bool CreateFile(const std::string& filePath, const std::string& content = "");
    
    /**
     * @brief Create new directory
     */
    static bool CreateDirectory(const std::string& dirPath);
    
    /**
     * @brief Delete file
     */
    static bool DeleteFile(const std::string& filePath);
    
    /**
     * @brief Delete directory (recursive)
     */
    static bool DeleteDirectory(const std::string& dirPath);
    
    /**
     * @brief Rename file or directory
     */
    static bool Rename(const std::string& oldPath, const std::string& newPath);
    
    /**
     * @brief Copy file
     */
    static bool CopyFile(const std::string& srcPath, const std::string& dstPath);
    
    /**
     * @brief Check if file exists
     */
    static bool FileExists(const std::string& filePath);
    
    /**
     * @brief Check if directory exists
     */
    static bool DirectoryExists(const std::string& dirPath);
    
    /**
     * @brief Get file size
     */
    static size_t GetFileSize(const std::string& filePath);
};

} // namespace UI
} // namespace Engine
