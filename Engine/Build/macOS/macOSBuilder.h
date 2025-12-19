#pragma once

#include "../PlatformBuilder.h"
#include <string>

namespace Engine::Build {

// macOS平台构建器
class macOSBuilder : public IPlatformBuilder {
public:
    macOSBuilder() = default;
    ~macOSBuilder() override = default;
    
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
    // 生成Info.plist文件
    bool GenerateInfoPlist(const BuildOptions& options, const std::string& outputPath);
    
    // 创建.app Bundle结构
    bool CreateAppBundle(const BuildOptions& options, const std::string& outputPath);
};

} // namespace Engine::Build
