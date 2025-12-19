#pragma once

#include "../PlatformBuilder.h"
#include <string>

namespace Engine::Build {

// Windows平台构建器
class WindowsBuilder : public IPlatformBuilder {
public:
    WindowsBuilder() = default;
    ~WindowsBuilder() override = default;
    
    // IPlatformBuilder接口实现
    bool Prepare(const BuildOptions& options, const std::string& tempPath) override;
    bool CopyExecutable(const BuildOptions& options, 
                       const std::string& sourceExe, 
                       const std::string& outputPath) override;
    bool CopyDependencies(const BuildOptions& options, 
                         const std::string& outputPath) override;
    bool CopyResources(const BuildOptions& options, 
                     const std::string& sourcePath, 
                     const std::string& outputPath) override;
    bool GenerateLaunchConfig(const BuildOptions& options, 
                             const std::string& outputPath) override;
    bool SetExecutablePermissions(const std::string& exePath) override;
    bool Finalize(const BuildOptions& options, const std::string& outputPath) override;
    
    std::string GetExecutableExtension() const override { return ".exe"; }
    std::string GetOutputDirectoryStructure(const BuildOptions& options) const override;
    
private:
    // 生成应用清单文件（app.manifest）
    bool GenerateAppManifest(const BuildOptions& options, const std::string& outputPath);
    
    // 复制图标文件
    bool CopyIcon(const BuildOptions& options, const std::string& outputPath);
};

} // namespace Engine::Build
