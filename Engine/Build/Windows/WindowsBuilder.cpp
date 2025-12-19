#include "WindowsBuilder.h"
#include "../../../Core/Log.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstdlib>

namespace Engine::Build {
namespace fs = std::filesystem;

bool WindowsBuilder::Prepare(const BuildOptions& options, const std::string& tempPath) {
    // Windows构建准备：创建必要的目录结构
    fs::path outputPath = options.outputPath;
    
    try {
        // 创建主输出目录
        fs::create_directories(outputPath);
        
        // 创建数据目录（Windows通常将数据放在可执行文件同目录）
        fs::create_directories(outputPath / "Data");
        fs::create_directories(outputPath / "Scenes");
        
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool WindowsBuilder::CopyExecutable(const BuildOptions& options, 
                                   const std::string& sourceExe, 
                                   const std::string& outputPath) {
    if (!fs::exists(sourceExe)) {
        // 如果源文件不存在，创建占位符（实际构建中应该从构建系统获取）
        fs::path destExe = fs::path(outputPath) / (options.productName + ".exe");
        
        // 创建空文件作为占位符
        std::ofstream file(destExe);
        if (!file.is_open()) {
            return false;
        }
        file << "Placeholder executable\n";
        return true;
    }
    
    try {
        fs::path destExe = fs::path(outputPath) / (options.productName + ".exe");
        fs::copy_file(sourceExe, destExe, fs::copy_options::overwrite_existing);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool WindowsBuilder::CopyDependencies(const BuildOptions& options, 
                                     const std::string& outputPath) {
    // Windows依赖库复制
    // Note: Requires actual DLL files to be present in build directories
    // This implementation provides framework for dependency detection and copying
    
    fs::path depsDir = fs::path(outputPath) / "Dependencies";
    try {
        fs::create_directories(depsDir);
        
        // List of common dependency DLLs to look for
        std::vector<std::string> dependencyDlls = {
            "mono-2.0-sgen.dll",           // Mono runtime
            "mono-2.0-sgen.pdb",           // Mono debug symbols (optional)
            "OpenAL32.dll",                 // OpenAL audio library
            "wrap_oal.dll",                 // OpenAL wrapper (alternative)
            "SDL2.dll",                     // SDL2 library
            "SDL2_mixer.dll",               // SDL2 mixer (if used)
            "zlib1.dll",                    // zlib compression
            "libzlib.dll",                  // zlib alternative name
        };
        
        // Common search paths for dependencies
        std::vector<fs::path> searchPaths = {
            fs::current_path(),                                    // Current directory
            fs::current_path() / "ThirdParty" / "bin",            // ThirdParty/bin
            fs::current_path() / "ThirdParty" / "lib",            // ThirdParty/lib
            fs::current_path() / "Builds" / "Windows" / "bin",    // Build output
            fs::path(std::getenv("PROGRAMFILES")) / "Mono" / "bin", // Mono installation
        };
        
        // Add CMake binary directory if set
        const char* cmakeBuildDir = std::getenv("CMAKE_BINARY_DIR");
        if (cmakeBuildDir) {
            searchPaths.push_back(fs::path(cmakeBuildDir));
            searchPaths.push_back(fs::path(cmakeBuildDir) / "bin");
            searchPaths.push_back(fs::path(cmakeBuildDir) / "lib");
        }
        
        // Copy found dependencies
        std::vector<std::string> foundDependencies;
        for (const auto& dllName : dependencyDlls) {
            bool found = false;
            for (const auto& searchPath : searchPaths) {
                if (!fs::exists(searchPath)) {
                    continue;
                }
                
                fs::path dllPath = searchPath / dllName;
                if (fs::exists(dllPath)) {
                    fs::path destPath = depsDir / dllName;
                    try {
                        fs::copy_file(dllPath, destPath, fs::copy_options::overwrite_existing);
                        foundDependencies.push_back(dllName);
                        found = true;
                        break;
                    } catch (const std::exception& e) {
                        Core::Log::WarningFmt("Failed to copy dependency %s: %s", dllName.c_str(), e.what());
                    }
                }
            }
            
            if (!found) {
                Core::Log::WarningFmt("Dependency not found: %s (will be skipped)", dllName.c_str());
            }
        }
        
        // Create dependency manifest
        std::ofstream manifest(depsDir / "dependencies.txt");
        if (manifest.is_open()) {
            manifest << "Dependencies:\n";
            manifest << "==============\n\n";
            manifest << "Found dependencies:\n";
            for (const auto& dep : foundDependencies) {
                manifest << "  - " << dep << "\n";
            }
            manifest << "\n";
            manifest << "Missing dependencies (may be statically linked or not required):\n";
            for (const auto& dllName : dependencyDlls) {
                if (std::find(foundDependencies.begin(), foundDependencies.end(), dllName) == foundDependencies.end()) {
                    manifest << "  - " << dllName << "\n";
                }
            }
            manifest.close();
        }
        
        // Also copy to main output directory (Windows typically expects DLLs next to exe)
        for (const auto& dep : foundDependencies) {
            fs::path sourcePath = depsDir / dep;
            fs::path destPath = fs::path(outputPath) / dep;
            try {
                fs::copy_file(sourcePath, destPath, fs::copy_options::overwrite_existing);
            } catch (const std::exception& e) {
                Core::Log::WarningFmt("Failed to copy dependency to output directory %s: %s", dep.c_str(), e.what());
            }
        }
        
        return true;
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("WindowsBuilder::CopyDependencies: Exception: %s", e.what());
        return false;
    }
}

bool WindowsBuilder::CopyResources(const BuildOptions& options, 
                                  const std::string& sourcePath, 
                                  const std::string& outputPath) {
    if (!fs::exists(sourcePath)) {
        return true;  // 源路径不存在，跳过
    }
    
    try {
        fs::path destPath = fs::path(outputPath) / "Data";
        fs::create_directories(destPath);
        
        // 递归复制资源文件
        fs::copy(sourcePath, destPath, 
                fs::copy_options::recursive | fs::copy_options::overwrite_existing);
        
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool WindowsBuilder::GenerateLaunchConfig(const BuildOptions& options, 
                                         const std::string& outputPath) {
    // 生成启动配置文件（config.json）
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

bool WindowsBuilder::SetExecutablePermissions(const std::string& exePath) {
    // Windows不需要设置可执行权限
    (void)exePath;  // 未使用参数
    return true;
}

bool WindowsBuilder::Finalize(const BuildOptions& options, const std::string& outputPath) {
    // 生成应用清单
    if (!GenerateAppManifest(options, outputPath)) {
        return false;
    }
    
    // 复制图标（如果提供）
    if (!options.iconPath.empty()) {
        CopyIcon(options, outputPath);
    }
    
    return true;
}

std::string WindowsBuilder::GetOutputDirectoryStructure(const BuildOptions& options) {
    std::ostringstream oss;
    oss << options.productName << "/\n";
    oss << "  " << options.productName << ".exe\n";
    oss << "  Data/\n";
    oss << "  Scenes/\n";
    oss << "  Dependencies/\n";
    oss << "  config.json\n";
    return oss.str();
}

bool WindowsBuilder::GenerateAppManifest(const BuildOptions& options, const std::string& outputPath) {
    fs::path manifestPath = fs::path(outputPath) / (options.productName + ".exe.manifest");
    
    std::ofstream manifest(manifestPath);
    if (!manifest.is_open()) {
        return false;
    }
    
    manifest << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n";
    manifest << "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\">\n";
    manifest << "  <assemblyIdentity\n";
    manifest << "    name=\"" << options.companyName << "." << options.productName << "\"\n";
    manifest << "    version=\"" << options.version << ".0\"\n";
    manifest << "    processorArchitecture=\"*\"\n";
    manifest << "    type=\"win32\"\n";
    manifest << "  />\n";
    manifest << "  <description>" << options.productName << "</description>\n";
    manifest << "  <trustInfo xmlns=\"urn:schemas-microsoft-com:asm.v3\">\n";
    manifest << "    <security>\n";
    manifest << "      <requestedPrivileges>\n";
    manifest << "        <requestedExecutionLevel level=\"asInvoker\" uiAccess=\"false\" />\n";
    manifest << "      </requestedPrivileges>\n";
    manifest << "    </security>\n";
    manifest << "  </trustInfo>\n";
    manifest << "</assembly>\n";
    
    return true;
}

bool WindowsBuilder::CopyIcon(const BuildOptions& options, const std::string& outputPath) {
    if (!fs::exists(options.iconPath)) {
        return true;  // 图标文件不存在，跳过
    }
    
    try {
        fs::path destIcon = fs::path(outputPath) / "icon.ico";
        fs::copy_file(options.iconPath, destIcon, fs::copy_options::overwrite_existing);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

} // namespace Engine::Build
