#include "macOSBuilder.h"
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

bool macOSBuilder::Prepare(const BuildOptions& options, const std::string& tempPath) {
    fs::path outputPath = options.outputPath;
    
    try {
        // macOS使用.app Bundle结构
        fs::path appBundle = outputPath / (options.productName + ".app");
        fs::path contents = appBundle / "Contents";
        fs::path macos = contents / "MacOS";
        fs::path resources = contents / "Resources";
        
        fs::create_directories(macos);
        fs::create_directories(resources);
        fs::create_directories(resources / "Data");
        fs::create_directories(resources / "Scenes");
        
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool macOSBuilder::CopyExecutable(const BuildOptions& options, 
                                 const std::string& sourceExe, 
                                 const std::string& outputPath) {
    fs::path appBundle = fs::path(outputPath) / (options.productName + ".app");
    fs::path macos = appBundle / "Contents" / "MacOS";
    fs::path destExe = macos / options.productName;
    
    if (!fs::exists(sourceExe)) {
        std::ofstream file(destExe);
        if (!file.is_open()) {
            return false;
        }
        file << "#!/bin/bash\n";
        file << "# Placeholder executable\n";
        return true;
    }
    
    try {
        fs::copy_file(sourceExe, destExe, fs::copy_options::overwrite_existing);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool macOSBuilder::CopyDependencies(const BuildOptions& options, 
                                   const std::string& outputPath) {
    // macOS依赖库复制
    // Note: Requires actual Framework bundles or .dylib files to be present
    // This implementation provides framework for dependency detection and copying
    
    fs::path appBundle = fs::path(outputPath) / (options.productName + ".app");
    fs::path frameworks = appBundle / "Contents" / "Frameworks";
    
    try {
        fs::create_directories(frameworks);
        
        // List of common dependency frameworks and dylibs to look for
        std::vector<std::string> dependencyFrameworks = {
            "Mono.framework",               // Mono runtime framework
            "OpenAL.framework",             // OpenAL audio framework
            "SDL2.framework",                // SDL2 framework
        };
        
        std::vector<std::string> dependencyDylibs = {
            "libmono-2.0.dylib",            // Mono runtime dylib
            "libmonosgen-2.0.dylib",        // Mono SGen GC dylib
            "libopenal.dylib",               // OpenAL dylib
            "libSDL2.dylib",                 // SDL2 dylib
            "libz.dylib",                    // zlib dylib
        };
        
        // Common search paths for dependencies
        std::vector<fs::path> searchPaths = {
            fs::current_path(),                                    // Current directory
            fs::current_path() / "ThirdParty" / "Frameworks",     // ThirdParty/Frameworks
            fs::current_path() / "ThirdParty" / "lib",           // ThirdParty/lib
            fs::current_path() / "Builds" / "macOS" / "Frameworks", // Build output
            fs::path("/Library/Frameworks"),                       // System Frameworks
            fs::path("/usr/local/lib"),                            // Local lib directory
        };
        
        // Add CMake binary directory if set
        const char* cmakeBuildDir = std::getenv("CMAKE_BINARY_DIR");
        if (cmakeBuildDir) {
            searchPaths.push_back(fs::path(cmakeBuildDir));
            searchPaths.push_back(fs::path(cmakeBuildDir) / "Frameworks");
            searchPaths.push_back(fs::path(cmakeBuildDir) / "lib");
        }
        
        // Copy found frameworks
        std::vector<std::string> foundDependencies;
        for (const auto& frameworkName : dependencyFrameworks) {
            bool found = false;
            for (const auto& searchPath : searchPaths) {
                if (!fs::exists(searchPath)) {
                    continue;
                }
                
                fs::path frameworkPath = searchPath / frameworkName;
                if (fs::exists(frameworkPath) && fs::is_directory(frameworkPath)) {
                    fs::path destPath = frameworks / frameworkName;
                    try {
                        // Copy entire framework bundle
                        fs::copy(frameworkPath, destPath, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
                        foundDependencies.push_back(frameworkName);
                        found = true;
                        break;
                    } catch (const std::exception& e) {
                        Core::Log::WarningFmt("Failed to copy framework %s: %s", frameworkName.c_str(), e.what());
                    }
                }
            }
            
            if (!found) {
                Core::Log::WarningFmt("Framework not found: %s (may be system framework or statically linked)", frameworkName.c_str());
            }
        }
        
        // Copy found dylibs
        fs::path libDir = frameworks / "lib";
        fs::create_directories(libDir);
        
        for (const auto& dylibName : dependencyDylibs) {
            bool found = false;
            for (const auto& searchPath : searchPaths) {
                if (!fs::exists(searchPath)) {
                    continue;
                }
                
                fs::path dylibPath = searchPath / dylibName;
                if (fs::exists(dylibPath)) {
                    fs::path destPath = libDir / dylibName;
                    try {
                        fs::copy_file(dylibPath, destPath, fs::copy_options::overwrite_existing);
                        foundDependencies.push_back(dylibName);
                        found = true;
                        break;
                    } catch (const std::exception& e) {
                        Core::Log::WarningFmt("Failed to copy dylib %s: %s", dylibName.c_str(), e.what());
                    }
                }
            }
            
            if (!found) {
                Core::Log::WarningFmt("Dylib not found: %s (may be system library or statically linked)", dylibName.c_str());
            }
        }
        
        // Create dependency manifest
        std::ofstream manifest(frameworks / "dependencies.txt");
        if (manifest.is_open()) {
            manifest << "Dependencies:\n";
            manifest << "==============\n\n";
            manifest << "Found dependencies:\n";
            for (const auto& dep : foundDependencies) {
                manifest << "  - " << dep << "\n";
            }
            manifest << "\n";
            manifest << "Missing dependencies (may be system frameworks/libraries or statically linked):\n";
            for (const auto& frameworkName : dependencyFrameworks) {
                if (std::find(foundDependencies.begin(), foundDependencies.end(), frameworkName) == foundDependencies.end()) {
                    manifest << "  - " << frameworkName << "\n";
                }
            }
            for (const auto& dylibName : dependencyDylibs) {
                if (std::find(foundDependencies.begin(), foundDependencies.end(), dylibName) == foundDependencies.end()) {
                    manifest << "  - " << dylibName << "\n";
                }
            }
            manifest << "\n";
            manifest << "Note: System frameworks (e.g., Cocoa, OpenGL) are already available\n";
            manifest << "and don't need to be copied.\n";
            manifest.close();
        }
        
        return true;
    } catch (const std::exception& e) {
        Core::Log::ErrorFmt("macOSBuilder::CopyDependencies: Exception: %s", e.what());
        return false;
    }
}

bool macOSBuilder::CopyResources(const BuildOptions& options, 
                                const std::string& sourcePath, 
                                const std::string& outputPath) {
    if (!fs::exists(sourcePath)) {
        return true;
    }
    
    try {
        fs::path appBundle = fs::path(outputPath) / (options.productName + ".app");
        fs::path resources = appBundle / "Contents" / "Resources" / "Data";
        fs::create_directories(resources);
        fs::copy(sourcePath, resources, 
                fs::copy_options::recursive | fs::copy_options::overwrite_existing);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool macOSBuilder::GenerateLaunchConfig(const BuildOptions& options, 
                                       const std::string& outputPath) {
    fs::path appBundle = fs::path(outputPath) / (options.productName + ".app");
    fs::path resources = appBundle / "Contents" / "Resources";
    fs::path configPath = resources / "config.json";
    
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

bool macOSBuilder::SetExecutablePermissions(const std::string& exePath) {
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

bool macOSBuilder::Finalize(const BuildOptions& options, const std::string& outputPath) {
    // 生成Info.plist
    if (!GenerateInfoPlist(options, outputPath)) {
        return false;
    }
    
    // 确保.app Bundle结构正确
    if (!CreateAppBundle(options, outputPath)) {
        return false;
    }
    
    // Code signing (optional, but recommended for distribution)
    // Note: Requires code signing certificate and identity
    // This is a framework - actual signing requires certificates
    if (!options.developmentBuild) {
        // For release builds, attempt code signing if identity is provided
        // Code signing identity would typically come from build options or environment
        const char* codeSignIdentity = std::getenv("CODE_SIGN_IDENTITY");
        if (codeSignIdentity && strlen(codeSignIdentity) > 0) {
            if (!CodeSignAppBundle(options, outputPath, codeSignIdentity)) {
                Core::Log::Warning("macOSBuilder::Finalize: Code signing failed or skipped");
                // Don't fail the build if code signing fails
            }
        } else {
            Core::Log::Info("macOSBuilder::Finalize: Code signing skipped (no identity provided)");
        }
    }
    
    return true;
}

std::string macOSBuilder::GetOutputDirectoryStructure(const BuildOptions& options) {
    std::ostringstream oss;
    oss << options.productName << ".app/\n";
    oss << "  Contents/\n";
    oss << "    MacOS/\n";
    oss << "      " << options.productName << "\n";
    oss << "    Resources/\n";
    oss << "      Data/\n";
    oss << "      Scenes/\n";
    oss << "      config.json\n";
    oss << "      Info.plist\n";
    oss << "    Frameworks/\n";
    return oss.str();
}

bool macOSBuilder::GenerateInfoPlist(const BuildOptions& options, const std::string& outputPath) {
    fs::path appBundle = fs::path(outputPath) / (options.productName + ".app");
    fs::path infoPlist = appBundle / "Contents" / "Info.plist";
    
    std::ofstream plist(infoPlist);
    if (!plist.is_open()) {
        return false;
    }
    
    plist << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    plist << "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n";
    plist << "<plist version=\"1.0\">\n";
    plist << "<dict>\n";
    plist << "  <key>CFBundleExecutable</key>\n";
    plist << "  <string>" << options.productName << "</string>\n";
    plist << "  <key>CFBundleIdentifier</key>\n";
    plist << "  <string>com." << options.companyName << "." << options.productName << "</string>\n";
    plist << "  <key>CFBundleName</key>\n";
    plist << "  <string>" << options.productName << "</string>\n";
    plist << "  <key>CFBundleVersion</key>\n";
    plist << "  <string>" << options.version << "</string>\n";
    plist << "  <key>CFBundleShortVersionString</key>\n";
    plist << "  <string>" << options.version << "</string>\n";
    plist << "  <key>CFBundlePackageType</key>\n";
    plist << "  <string>APPL</string>\n";
    plist << "  <key>LSMinimumSystemVersion</key>\n";
    plist << "  <string>10.13</string>\n";
    plist << "</dict>\n";
    plist << "</plist>\n";
    
    return true;
}

bool macOSBuilder::CreateAppBundle(const BuildOptions& options, const std::string& outputPath) {
    // 确保.app Bundle结构完整
    fs::path appBundle = fs::path(outputPath) / (options.productName + ".app");
    
    if (!fs::exists(appBundle)) {
        return false;
    }
    
    // 确保所有必要的目录存在
    fs::path contents = appBundle / "Contents";
    fs::path macos = contents / "MacOS";
    fs::path resources = contents / "Resources";
    fs::path frameworks = contents / "Frameworks";
    
    try {
        fs::create_directories(macos);
        fs::create_directories(resources);
        fs::create_directories(frameworks);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool macOSBuilder::CodeSignAppBundle(const BuildOptions& options, const std::string& outputPath, const std::string& identity) {
    // Code sign the .app bundle
    // Note: Requires codesign tool and valid signing identity
    // This is a framework implementation - actual signing requires certificates
    
    fs::path appBundle = fs::path(outputPath) / (options.productName + ".app");
    if (!fs::exists(appBundle)) {
        Core::Log::Error("macOSBuilder::CodeSignAppBundle: App bundle not found");
        return false;
    }
    
    // Build codesign command
    std::string appBundlePath = appBundle.string();
    std::string command = "codesign --force --deep --sign \"" + identity + "\" \"" + appBundlePath + "\"";
    
    // Execute codesign command
    int result = std::system(command.c_str());
    if (result != 0) {
        Core::Log::WarningFmt("macOSBuilder::CodeSignAppBundle: Code signing failed with code %d", result);
        Core::Log::Warning("macOSBuilder::CodeSignAppBundle: Make sure you have a valid code signing identity");
        return false;
    }
    
    Core::Log::InfoFmt("macOSBuilder::CodeSignAppBundle: Successfully signed app bundle with identity: %s", identity.c_str());
    return true;
}

} // namespace Engine::Build
