#pragma once

#include "BuildOptions.h"
#include "PlatformBuilder.h"
#include <string>
#include <functional>
#include <memory>

namespace Engine::Build {

// 构建进度回调
using BuildProgressCallback = std::function<void(const std::string& step, float progress)>;

// 构建结果
struct BuildResult {
    bool success = false;
    std::string errorMessage;
    std::string outputPath;
    
    BuildResult() = default;
    BuildResult(bool s, const std::string& msg = "") 
        : success(s), errorMessage(msg) {}
};

// 构建管道
class BuildPipeline {
public:
    BuildPipeline();
    ~BuildPipeline();
    
    // 执行构建
    BuildResult Build(const BuildOptions& options);
    
    // 设置进度回调
    void SetProgressCallback(BuildProgressCallback callback) {
        m_progressCallback = callback;
    }
    
    // 获取默认输出路径（基于目标平台）
    static std::string GetDefaultOutputPath(BuildTarget target, const std::string& productName);
    
private:
    // 构建步骤
    bool PrepareBuild(const BuildOptions& options);
    bool BuildScenes(const BuildOptions& options);
    bool BuildAssets(const BuildOptions& options);
    bool BuildScripts(const BuildOptions& options);
    bool PackageBuild(const BuildOptions& options);
    void CleanupBuild();
    
    // 报告进度
    void ReportProgress(const std::string& step, float progress);
    
    // 构建状态
    BuildOptions m_currentOptions;
    std::string m_buildTempPath;
    std::string m_buildOutputPath;
    
    // 进度回调
    BuildProgressCallback m_progressCallback;
    
    // 平台构建器（延迟初始化）
    std::unique_ptr<IPlatformBuilder> m_platformBuilder;
    
    // 创建平台构建器
    IPlatformBuilder* CreatePlatformBuilder(BuildTarget target);
};

} // namespace Engine::Build
