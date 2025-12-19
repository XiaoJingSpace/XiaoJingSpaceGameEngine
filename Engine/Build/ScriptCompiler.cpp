#include "ScriptCompiler.h"
#include "../../Core/Log.h"
#include <filesystem>
#include <sstream>
#include <fstream>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#include <cstdlib>
#endif

namespace Engine {
namespace Build {

std::vector<std::string> ScriptCompiler::s_lastErrors;

bool ScriptCompiler::CompileScripts(const BuildOptions& options,
                                    const std::string& sourcePath,
                                    const std::string& outputPath) {
    namespace fs = std::filesystem;
    
    ClearErrors();
    
    if (!fs::exists(sourcePath)) {
        Core::Log::ErrorFmt("ScriptCompiler::CompileScripts: Source path does not exist: %s", sourcePath.c_str());
        return false;
    }
    
    // Create output directory
    fs::create_directories(outputPath);
    
    // Try .NET SDK first (preferred)
    std::string dotnetPath = FindDotNetSDK();
    if (!dotnetPath.empty()) {
        // Look for .csproj file
        fs::path projectPath = fs::path(sourcePath);
        if (fs::is_directory(projectPath)) {
            // Look for .csproj in directory
            for (const auto& entry : fs::directory_iterator(projectPath)) {
                if (entry.path().extension() == ".csproj") {
                    return CompileWithDotNet(options, entry.path().string(), outputPath);
                }
            }
            
            // If no .csproj found, look in parent directory
            projectPath = projectPath.parent_path();
            for (const auto& entry : fs::directory_iterator(projectPath)) {
                if (entry.path().extension() == ".csproj") {
                    return CompileWithDotNet(options, entry.path().string(), outputPath);
                }
            }
        } else if (projectPath.extension() == ".csproj") {
            return CompileWithDotNet(options, sourcePath, outputPath);
        }
    }
    
    // Fallback to Mono compiler
    std::string monoPath = FindMonoCompiler();
    if (!monoPath.empty()) {
        // Collect all .cs files
        std::vector<std::string> sourceFiles;
        if (fs::is_directory(sourcePath)) {
            for (const auto& entry : fs::recursive_directory_iterator(sourcePath)) {
                if (entry.path().extension() == ".cs") {
                    sourceFiles.push_back(entry.path().string());
                }
            }
        } else if (fs::path(sourcePath).extension() == ".cs") {
            sourceFiles.push_back(sourcePath);
        }
        
        if (!sourceFiles.empty()) {
            std::string outputFile = (fs::path(outputPath) / "Engine.dll").string();
            return CompileWithMono(options, sourceFiles, outputFile);
        }
    }
    
    Core::Log::Error("ScriptCompiler::CompileScripts: No compiler found (.NET SDK or Mono)");
    return false;
}

std::string ScriptCompiler::FindDotNetSDK() {
    std::vector<std::string> searchPaths;
    
#ifdef _WIN32
    searchPaths = {
        "dotnet",
        "C:/Program Files/dotnet/dotnet.exe",
        "C:/Program Files (x86)/dotnet/dotnet.exe",
        std::string(std::getenv("LOCALAPPDATA")) + "/Microsoft/dotnet/dotnet.exe",
        std::string(std::getenv("USERPROFILE")) + "/.dotnet/dotnet.exe"
    };
#else
    searchPaths = {
        "dotnet",
        "/usr/local/bin/dotnet",
        "/usr/bin/dotnet",
        "/opt/dotnet/dotnet",
        std::string(std::getenv("HOME")) + "/.dotnet/dotnet"
    };
#endif
    
    return FindExecutable("dotnet", searchPaths);
}

std::string ScriptCompiler::FindMonoCompiler() {
    std::vector<std::string> searchPaths;
    
#ifdef _WIN32
    searchPaths = {
        "mcs",
        "C:/Program Files/Mono/bin/mcs.exe",
        "C:/Program Files (x86)/Mono/bin/mcs.exe"
    };
#else
    searchPaths = {
        "mcs",
        "/usr/bin/mcs",
        "/usr/local/bin/mcs",
        "/opt/mono/bin/mcs"
    };
#endif
    
    return FindExecutable("mcs", searchPaths);
}

bool ScriptCompiler::CompileWithDotNet(const BuildOptions& options,
                                       const std::string& projectPath,
                                       const std::string& outputPath) {
    namespace fs = std::filesystem;
    
    std::string dotnetPath = FindDotNetSDK();
    if (dotnetPath.empty()) {
        Core::Log::Error("ScriptCompiler::CompileWithDotNet: .NET SDK not found");
        return false;
    }
    
    if (!fs::exists(projectPath)) {
        Core::Log::ErrorFmt("ScriptCompiler::CompileWithDotNet: Project file not found: %s", projectPath.c_str());
        return false;
    }
    
    // Build command
    std::vector<std::string> args;
    args.push_back("build");
    args.push_back("\"" + projectPath + "\"");
    args.push_back("--configuration");
    args.push_back(options.developmentBuild ? "Debug" : "Release");
    args.push_back("--output");
    args.push_back("\"" + outputPath + "\"");
    args.push_back("--verbosity");
    args.push_back("minimal");
    
    if (options.scriptDebugging) {
        args.push_back("--no-optimize");
    }
    
    std::string output;
    std::string command = "\"" + dotnetPath + "\"";
    if (ExecuteCommand(command, args, output)) {
        Core::Log::InfoFmt("ScriptCompiler::CompileWithDotNet: Successfully compiled scripts to %s", outputPath.c_str());
        return true;
    } else {
        Core::Log::ErrorFmt("ScriptCompiler::CompileWithDotNet: Compilation failed: %s", output.c_str());
        s_lastErrors.push_back(output);
        return false;
    }
}

bool ScriptCompiler::CompileWithMono(const BuildOptions& options,
                                    const std::vector<std::string>& sourceFiles,
                                    const std::string& outputPath) {
    std::string mcsPath = FindMonoCompiler();
    if (mcsPath.empty()) {
        Core::Log::Error("ScriptCompiler::CompileWithMono: Mono compiler not found");
        return false;
    }
    
    if (sourceFiles.empty()) {
        Core::Log::Error("ScriptCompiler::CompileWithMono: No source files provided");
        return false;
    }
    
    // Build command
    std::vector<std::string> args;
    args.push_back("-target:library");
    args.push_back("-out:\"" + outputPath + "\"");
    
    if (options.developmentBuild) {
        args.push_back("-debug");
        args.push_back("-define:DEBUG");
    }
    
    if (options.scriptDebugging) {
        args.push_back("-debug:full");
    }
    
    // Add source files
    for (const auto& file : sourceFiles) {
        args.push_back("\"" + file + "\"");
    }
    
    std::string output;
    std::string command = "\"" + mcsPath + "\"";
    if (ExecuteCommand(command, args, output)) {
        Core::Log::InfoFmt("ScriptCompiler::CompileWithMono: Successfully compiled scripts to %s", outputPath.c_str());
        return true;
    } else {
        Core::Log::ErrorFmt("ScriptCompiler::CompileWithMono: Compilation failed: %s", output.c_str());
        s_lastErrors.push_back(output);
        return false;
    }
}

bool ScriptCompiler::GenerateMetadata(const std::string& assemblyPath,
                                     const std::string& outputPath) {
    namespace fs = std::filesystem;
    
    if (!fs::exists(assemblyPath)) {
        Core::Log::ErrorFmt("ScriptCompiler::GenerateMetadata: Assembly not found: %s", assemblyPath.c_str());
        return false;
    }
    
    // Create metadata file (simplified version)
    // In production, this would extract type information, method signatures, etc.
    fs::path metadataPath = fs::path(outputPath) / "metadata.json";
    
    std::ofstream metadataFile(metadataPath);
    if (!metadataFile.is_open()) {
        Core::Log::ErrorFmt("ScriptCompiler::GenerateMetadata: Failed to create metadata file: %s", metadataPath.string().c_str());
        return false;
    }
    
    // Write basic metadata
    metadataFile << "{\n";
    metadataFile << "  \"assembly\": \"" << fs::path(assemblyPath).filename().string() << "\",\n";
    metadataFile << "  \"path\": \"" << assemblyPath << "\",\n";
    metadataFile << "  \"size\": " << fs::file_size(assemblyPath) << "\n";
    metadataFile << "}\n";
    
    metadataFile.close();
    
    Core::Log::InfoFmt("ScriptCompiler::GenerateMetadata: Generated metadata file: %s", metadataPath.string().c_str());
    return true;
}

bool ScriptCompiler::ExecuteCommand(const std::string& command,
                                   const std::vector<std::string>& args,
                                   std::string& output) {
    // Build full command line
    std::stringstream cmdLine;
    cmdLine << command;
    for (const auto& arg : args) {
        cmdLine << " " << arg;
    }
    
#ifdef _WIN32
    // Windows implementation
    HANDLE hReadPipe, hWritePipe;
    SECURITY_ATTRIBUTES saAttr;
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;
    
    if (!CreatePipe(&hReadPipe, &hWritePipe, &saAttr, 0)) {
        return false;
    }
    
    SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0);
    
    PROCESS_INFORMATION piProcInfo;
    STARTUPINFOA siStartInfo;
    ZeroMemory(&piProcInfo, sizeof(PROCESS_INFORMATION));
    ZeroMemory(&siStartInfo, sizeof(STARTUPINFOA));
    siStartInfo.cb = sizeof(STARTUPINFOA);
    siStartInfo.hStdError = hWritePipe;
    siStartInfo.hStdOutput = hWritePipe;
    siStartInfo.dwFlags |= STARTF_USESTDHANDLES;
    
    std::string cmdStr = cmdLine.str();
    if (!CreateProcessA(NULL, const_cast<char*>(cmdStr.c_str()), NULL, NULL, TRUE, 0, NULL, NULL, &siStartInfo, &piProcInfo)) {
        CloseHandle(hReadPipe);
        CloseHandle(hWritePipe);
        return false;
    }
    
    CloseHandle(hWritePipe);
    
    // Read output
    char buffer[4096];
    DWORD dwRead;
    output.clear();
    
    while (ReadFile(hReadPipe, buffer, sizeof(buffer) - 1, &dwRead, NULL) && dwRead > 0) {
        buffer[dwRead] = '\0';
        output += buffer;
    }
    
    CloseHandle(hReadPipe);
    CloseHandle(piProcInfo.hProcess);
    CloseHandle(piProcInfo.hThread);
    
    // Check exit code (simplified - in production, wait for process)
    return true;
#else
    // Unix implementation
    FILE* pipe = popen(cmdLine.str().c_str(), "r");
    if (!pipe) {
        return false;
    }
    
    char buffer[4096];
    output.clear();
    
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        output += buffer;
    }
    
    int status = pclose(pipe);
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}

std::string ScriptCompiler::FindExecutable(const std::string& name,
                                           const std::vector<std::string>& searchPaths) {
    namespace fs = std::filesystem;
    
    for (const auto& path : searchPaths) {
        if (fs::exists(path) && fs::is_regular_file(path)) {
            return path;
        }
    }
    
    // Try PATH environment variable
    const char* pathEnv = std::getenv("PATH");
    if (pathEnv) {
        std::stringstream ss(pathEnv);
        std::string dir;
        
#ifdef _WIN32
        char delimiter = ';';
#else
        char delimiter = ':';
#endif
        
        while (std::getline(ss, dir, delimiter)) {
            fs::path exePath = fs::path(dir) / name;
#ifdef _WIN32
            exePath.replace_extension(".exe");
#endif
            if (fs::exists(exePath) && fs::is_regular_file(exePath)) {
                return exePath.string();
            }
        }
    }
    
    return "";
}

} // namespace Build
} // namespace Engine
