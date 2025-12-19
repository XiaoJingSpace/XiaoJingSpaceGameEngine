#pragma once

#include "BuildOptions.h"
#include <string>

namespace Engine::Build {

// 平台构建器基类
class IPlatformBuilder {
public:
    virtual ~IPlatformBuilder() = default;
    
    // 准备构建（创建输出目录等）
    virtual bool Prepare(const BuildOptions& options, const std::string& tempPath) = 0;
    
    // 复制可执行文件
    virtual bool CopyExecutable(const BuildOptions& options, 
                               const std::string& sourceExe, 
                               const std::string& outputPath) = 0;
    
    // 复制依赖库
    virtual bool CopyDependencies(const BuildOptions& options, 
                                  const std::string& outputPath) = 0;
    
    // 复制资源文件
    virtual bool CopyResources(const BuildOptions& options, 
                              const std::string& sourcePath, 
                              const std::string& outputPath) = 0;
    
    // 生成启动配置
    virtual bool GenerateLaunchConfig(const BuildOptions& options, 
                                     const std::string& outputPath) = 0;
    
    // 设置可执行文件权限（Linux/macOS）
    virtual bool SetExecutablePermissions(const std::string& exePath) = 0;
    
    // 最终化构建（打包、签名等）
    virtual bool Finalize(const BuildOptions& options, const std::string& outputPath) = 0;
    
    // 获取可执行文件扩展名
    virtual std::string GetExecutableExtension() const = 0;
    
    // 获取平台特定的输出目录结构
    virtual std::string GetOutputDirectoryStructure(const BuildOptions& options) const = 0;
};

} // namespace Engine::Build
