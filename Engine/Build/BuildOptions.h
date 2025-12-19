#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace Engine::Build {

// 构建目标平台
enum class BuildTarget {
    Windows,
    Linux,
    macOS,
    Android,
    iOS,
    WebGL
};

// 架构类型
enum class BuildArchitecture {
    x86_64,      // x64
    x86,         // x86 (32-bit)
    ARM64,       // ARM64
    ARM,         // ARM (32-bit)
    Universal    // Universal (macOS)
};

// 压缩类型
enum class CompressionType {
    None,        // 不压缩
    Default,     // 默认压缩
    LZ4,         // LZ4压缩
    LZMA         // LZMA压缩
};

// 脚本后端
enum class ScriptingBackend {
    Mono,        // Mono运行时
    IL2CPP       // IL2CPP（未来支持）
};

// 构建选项
struct BuildOptions {
    // 目标平台
    BuildTarget target = BuildTarget::Windows;
    
    // 架构
    BuildArchitecture architecture = BuildArchitecture::x86_64;
    
    // 脚本后端
    ScriptingBackend scriptingBackend = ScriptingBackend::Mono;
    
    // 输出路径
    std::string outputPath;
    
    // 场景列表（场景文件路径）
    std::vector<std::string> scenes;
    
    // 构建选项
    bool developmentBuild = false;      // 开发构建
    bool scriptDebugging = false;       // 脚本调试
    bool autoconnectProfiler = false;   // 自动连接分析器
    bool deepProfilingSupport = false;  // 深度分析支持
    bool scriptsOnlyBuild = false;      // 仅构建脚本
    
    // 压缩
    CompressionType compression = CompressionType::Default;
    
    // 应用信息（可选）
    std::string productName = "Game";
    std::string companyName = "Company";
    std::string version = "1.0.0";
    std::string iconPath;  // 图标路径
    std::string executablePath;  // 可执行文件路径（可选，如果不指定则自动查找）
    
    BuildOptions() = default;
    
    // 验证构建选项
    bool Validate() const;
    
    // 获取平台名称字符串
    std::string GetTargetName() const;
    
    // 获取架构名称字符串
    std::string GetArchitectureName() const;
};

} // namespace Engine::Build
