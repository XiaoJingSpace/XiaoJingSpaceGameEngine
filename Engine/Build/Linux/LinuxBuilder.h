#pragma once

#include "../PlatformBuilder.h"
#include <string>

namespace Engine::Build {

// Linux平台构建器
class LinuxBuilder : public IPlatformBuilder {
public:
    LinuxBuilder() = default;
    ~LinuxBuilder() override = default;
    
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
    
    std::string GetExecutableExtension() const override { return ""; }
    std::string GetOutputDirectoryStructure(const BuildOptions& options) const override;
    
private:
    // 生成.desktop文件（Linux桌面入口）
    bool GenerateDesktopFile(const BuildOptions& options, const std::string& outputPath);
};

} // namespace Engine::Build
