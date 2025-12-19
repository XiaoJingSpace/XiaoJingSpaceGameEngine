#include "FileOperations.h"
#include "../../Platform/PlatformManager.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace Engine {
namespace UI {

bool FileOperations::CreateFile(const std::string& filePath, const std::string& content) {
    try {
        // Create parent directory if it doesn't exist
        fs::path path(filePath);
        if (path.has_parent_path()) {
            fs::create_directories(path.parent_path());
        }
        
        std::ofstream file(filePath);
        if (!file.is_open()) {
            return false;
        }
        
        file << content;
        file.close();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool FileOperations::CreateDirectory(const std::string& dirPath) {
    try {
        return fs::create_directories(dirPath);
    } catch (const std::exception&) {
        return false;
    }
}

bool FileOperations::DeleteFile(const std::string& filePath) {
    try {
        if (fs::exists(filePath) && fs::is_regular_file(filePath)) {
            return fs::remove(filePath);
        }
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

bool FileOperations::DeleteDirectory(const std::string& dirPath) {
    try {
        if (fs::exists(dirPath) && fs::is_directory(dirPath)) {
            return fs::remove_all(dirPath) > 0;
        }
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

bool FileOperations::Rename(const std::string& oldPath, const std::string& newPath) {
    try {
        if (fs::exists(oldPath)) {
            fs::rename(oldPath, newPath);
            return true;
        }
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

bool FileOperations::CopyFile(const std::string& srcPath, const std::string& dstPath) {
    try {
        if (fs::exists(srcPath) && fs::is_regular_file(srcPath)) {
            // Create parent directory if needed
            fs::path dst(dstPath);
            if (dst.has_parent_path()) {
                fs::create_directories(dst.parent_path());
            }
            
            fs::copy_file(srcPath, dstPath, fs::copy_options::overwrite_existing);
            return true;
        }
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

bool FileOperations::FileExists(const std::string& filePath) {
    try {
        return fs::exists(filePath) && fs::is_regular_file(filePath);
    } catch (const std::exception&) {
        return false;
    }
}

bool FileOperations::DirectoryExists(const std::string& dirPath) {
    try {
        return fs::exists(dirPath) && fs::is_directory(dirPath);
    } catch (const std::exception&) {
        return false;
    }
}

size_t FileOperations::GetFileSize(const std::string& filePath) {
    try {
        if (fs::exists(filePath) && fs::is_regular_file(filePath)) {
            return fs::file_size(filePath);
        }
        return 0;
    } catch (const std::exception&) {
        return 0;
    }
}

} // namespace UI
} // namespace Engine
