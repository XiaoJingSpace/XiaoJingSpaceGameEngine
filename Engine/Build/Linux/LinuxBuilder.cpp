#include "LinuxBuilder.h"
#include "../../../Core/Log.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <dlfcn.h>

namespace Engine::Build {
namespace fs = std::filesystem;

bool LinuxBuilder::Prepare(const BuildOptions& options, const std::string& tempPath) {
    fs::path outputPath = options.outputPath;
    
    try {
        fs::create_directories(outputPath);
        fs::create_directories(outputPath / "Data");
        fs::create_directories(outputPath / "Scenes");
        fs::create_directories(outputPath / "lib");
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool LinuxBuilder::CopyExecutable(const BuildOptions& options, 
                                 const std::string& sourceExe, 
                                 const std::string& outputPath) {
    if (!fs::exists(sourceExe)) {
        fs::path destExe = fs::path(outputPath) / options.productName;
        std::ofstream file(destExe);
        if (!file.is_open()) {
            return false;
        }
        file << "#!/bin/bash\n";
        file << "# Placeholder executable\n";
        return true;
    }
    
    try {
        fs::path destExe = fs::path(outputPath) / options.productName;
        fs::copy_file(sourceExe, destExe, fs::copy_options::overwrite_existing);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool LinuxBuilder::CopyDependencies(const BuildOptions& options, 
                                   const std::string& outputPath) {
    // Linux依赖库复制
    // Note: Requires actual .so files to be present in build directories
    // This implementation provides framework for dependency detection and copying
    
    fs::path libDir = fs::path(outputPath) / "lib";
    try {
        fs::create_directories(libDir);
        
        // List of common dependency .so files to look for
        std::vector<std::string> dependencyLibs = {
            "libmono-2.0.so",              // Mono runtime
            "libmono-2.0.so.1",            // Mono runtime (versioned)
            "libmonosgen-2.0.so",          // Mono SGen GC
            "libmonosgen-2.0.so.1",        // Mono SGen GC (versioned)
            "libopenal.so",                 // OpenAL audio library
            "libopenal.so.1",               // OpenAL (versioned)
            "libSDL2.so",                   // SDL2 library
            "libSDL2-2.0.so",               // SDL2 (versioned)
            "libSDL2_mixer.so",             // SDL2 mixer (if used)
            "libz.so",                      // zlib compression
            "libz.so.1",                    // zlib (versioned)
        };
        
        // Common search paths for dependencies
        std::vector<fs::path> searchPaths = {
            fs::current_path(),                                    // Current directory
            fs::current_path() / "ThirdParty" / "lib",            // ThirdParty/lib
            fs::current_path() / "ThirdParty" / "bin",           // ThirdParty/bin
            fs::current_path() / "Builds" / "Linux" / "lib",     // Build output
            fs::path("/usr/lib"),                                  // System lib directory
            fs::path("/usr/local/lib"),                            // Local lib directory
        };
        
        // Add CMake binary directory if set
        const char* cmakeBuildDir = std::getenv("CMAKE_BINARY_DIR");
        if (cmakeBuildDir) {
            searchPaths.push_back(fs::path(cmakeBuildDir));
            searchPaths.push_back(fs::path(cmakeBuildDir) / "lib");
        }
        
        // Add LD_LIBRARY_PATH directories
        const char* ldLibraryPath = std::getenv("LD_LIBRARY_PATH");
        if (ldLibraryPath) {
            std::string pathStr(ldLibraryPath);
            size_t pos = 0;
            while ((pos = pathStr.find(':')) != std::string::npos) {
                std::string dir = pathStr.substr(0, pos);
                if (!dir.empty()) {
                    searchPaths.push_back(fs::path(dir));
                }
                pathStr.erase(0, pos + 1);
            }
            if (!pathStr.empty()) {
                searchPaths.push_back(fs::path(pathStr));
            }
        }
        
        // Copy found dependencies
        std::vector<std::string> foundDependencies;
        for (const auto& libName : dependencyLibs) {
            bool found = false;
            for (const auto& searchPath : searchPaths) {
                if (!fs::exists(searchPath)) {
                    continue;
                }
                
                fs::path libPath = searchPath / libName;
                if (fs::exists(libPath)) {
                    fs::path destPath = libDir / libName;
                    try {
                        fs::copy_file(libPath, destPath, fs::copy_options::overwrite_existing);
                        foundDependencies.push_back(libName);
                        found = true;
                        break;
                    } catch (const std::exception& e) {
                        Core::Log::WarningFmt("Failed to copy dependency %s: %s", libName.c_str(), e.what());
                    }
                }
            }
            
            if (!found) {
                Core::Log::WarningFmt("Dependency not found: %s (may be system library or statically linked)", libName.c_str());
            }
        }
        
        // Create dependency manifest
        std::ofstream manifest(libDir / "dependencies.txt");
        if (manifest.is_open()) {
            manifest << "Dependencies:\n";
            manifest << "==============\n\n";
            manifest << "Found dependencies:\n";
            for (const auto& dep : foundDependencies) {
                manifest << "  - " << dep << "\n";
            }
            manifest << "\n";
            manifest << "Missing dependencies (may be system libraries or statically linked):\n";
            for (const auto& libName : dependencyLibs) {
                if (std::find(foundDependencies.begin(), foundDependencies.end(), libName) == foundDependencies.end()) {
                    manifest << "  - " << libName << "\n";
                }
            }
            manifest << "\n";
            manifest << "Note: System libraries (e.g., libc, libpthread) are typically already installed\n";
            manifest << "and don't need to be copied.\n";
            manifest.close();
        }
        
        return true;
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("LinuxBuilder::CopyDependencies: Exception: %s", e.what());
        return false;
    }
}

bool LinuxBuilder::CopyResources(const BuildOptions& options, 
                                const std::string& sourcePath, 
                                const std::string& outputPath) {
    if (!fs::exists(sourcePath)) {
        return true;
    }
    
    try {
        fs::path destPath = fs::path(outputPath) / "Data";
        fs::create_directories(destPath);
        fs::copy(sourcePath, destPath, 
                fs::copy_options::recursive | fs::copy_options::overwrite_existing);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool LinuxBuilder::GenerateLaunchConfig(const BuildOptions& options, 
                                       const std::string& outputPath) {
    fs::path configPath = fs::path(outputPath) / "config.json";
    
    std::ofstream config(configPath);
    if (!config.is_open()) {
        return false;
    }
    
    config << "{\n";
    config << "  \"productName\": \"" << options.productName << "\",\n";
    config << "  \"version\": \"" << options.version << "\",\n";
    config << "  \"companyName\": \"" << options.companyName << "\",\n";
    config << "  \"developmentBuild\": " << (options.developmentBuild ? "true" : "false") << ",\n";
    config << "  \"scriptDebugging\": " << (options.scriptDebugging ? "true" : "false") << ",\n";
    config << "  \"scenes\": [\n";
    
    for (size_t i = 0; i < options.scenes.size(); ++i) {
        config << "    \"Scenes/Scene" << i << ".scene\"";
        if (i < options.scenes.size() - 1) {
            config << ",";
        }
        config << "\n";
    }
    
    config << "  ]\n";
    config << "}\n";
    
    return true;
}

bool LinuxBuilder::SetExecutablePermissions(const std::string& exePath) {
    // 设置可执行权限
    fs::path path(exePath);
    if (fs::exists(path)) {
        fs::permissions(path, 
                       fs::perms::owner_read | fs::perms::owner_write | fs::perms::owner_exec |
                       fs::perms::group_read | fs::perms::group_exec |
                       fs::perms::others_read | fs::perms::others_exec);
        return true;
    }
    return false;
}

bool LinuxBuilder::Finalize(const BuildOptions& options, const std::string& outputPath) {
    // 生成.desktop文件
    GenerateDesktopFile(options, outputPath);
    
    return true;
}

std::string LinuxBuilder::GetOutputDirectoryStructure(const BuildOptions& options) {
    std::ostringstream oss;
    oss << options.productName << "/\n";
    oss << "  " << options.productName << "\n";
    oss << "  Data/\n";
    oss << "  Scenes/\n";
    oss << "  lib/\n";
    oss << "  config.json\n";
    oss << "  " << options.productName << ".desktop\n";
    return oss.str();
}

bool LinuxBuilder::GenerateDesktopFile(const BuildOptions& options, const std::string& outputPath) {
    fs::path desktopPath = fs::path(outputPath) / (options.productName + ".desktop");
    
    std::ofstream desktop(desktopPath);
    if (!desktop.is_open()) {
        return false;
    }
    
    desktop << "[Desktop Entry]\n";
    desktop << "Type=Application\n";
    desktop << "Name=" << options.productName << "\n";
    desktop << "Comment=" << options.productName << " Game\n";
    desktop << "Exec=" << options.productName << "\n";
    desktop << "Icon=" << options.productName << "\n";
    desktop << "Terminal=false\n";
    desktop << "Categories=Game;\n";
    
    return true;
}

} // namespace Engine::Build
