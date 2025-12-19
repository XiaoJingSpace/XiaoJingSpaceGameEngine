#pragma once

#include "BuildOptions.h"
#include <string>
#include <vector>

namespace Engine {
namespace Build {

/**
 * @brief Script Compiler
 * 
 * Handles compilation of C# scripts during build process.
 * Supports Mono compiler integration and metadata generation.
 */
class ScriptCompiler {
public:
    /**
     * @brief Compile C# scripts
     * @param options Build options
     * @param sourcePath Path to C# source files
     * @param outputPath Output path for compiled assemblies
     * @return true if successful
     */
    static bool CompileScripts(const BuildOptions& options,
                              const std::string& sourcePath,
                              const std::string& outputPath);
    
    /**
     * @brief Find .NET SDK path
     * @return Path to dotnet executable, or empty if not found
     */
    static std::string FindDotNetSDK();
    
    /**
     * @brief Find Mono compiler path
     * @return Path to mcs/mono compiler, or empty if not found
     */
    static std::string FindMonoCompiler();
    
    /**
     * @brief Compile using .NET SDK
     * @param options Build options
     * @param projectPath Path to .csproj file
     * @param outputPath Output directory
     * @return true if successful
     */
    static bool CompileWithDotNet(const BuildOptions& options,
                                 const std::string& projectPath,
                                 const std::string& outputPath);
    
    /**
     * @brief Compile using Mono compiler
     * @param options Build options
     * @param sourceFiles List of C# source files
     * @param outputPath Output file path (.dll)
     * @return true if successful
     */
    static bool CompileWithMono(const BuildOptions& options,
                               const std::vector<std::string>& sourceFiles,
                               const std::string& outputPath);
    
    /**
     * @brief Generate metadata file for compiled assembly
     * @param assemblyPath Path to compiled assembly
     * @param outputPath Output path for metadata file
     * @return true if successful
     */
    static bool GenerateMetadata(const std::string& assemblyPath,
                                const std::string& outputPath);
    
    /**
     * @brief Get compilation errors from last compilation
     */
    static const std::vector<std::string>& GetLastErrors() { return s_lastErrors; }
    
    /**
     * @brief Clear last errors
     */
    static void ClearErrors() { s_lastErrors.clear(); }

private:
    static std::vector<std::string> s_lastErrors;
    
    // Helper to execute command and capture output
    static bool ExecuteCommand(const std::string& command,
                              const std::vector<std::string>& args,
                              std::string& output);
    
    // Helper to find executable in PATH
    static std::string FindExecutable(const std::string& name,
                                     const std::vector<std::string>& searchPaths);
};

} // namespace Build
} // namespace Engine
