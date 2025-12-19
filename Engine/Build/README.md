# Build System（构建系统）

Unity风格的构建管道系统，支持PC平台（Windows/Linux/macOS）的构建流程。

## 架构设计

### 核心组件

1. **BuildOptions** - 构建选项配置
   - 目标平台（Windows/Linux/macOS）
   - 架构（x86_64/x86/ARM64等）
   - 场景列表
   - 构建选项（开发构建、脚本调试等）

2. **BuildPipeline** - 构建管道
   - 统一的构建流程管理
   - 进度回调支持
   - 错误处理和清理

3. **IPlatformBuilder** - 平台构建器接口
   - 平台无关的构建接口
   - 各平台特定实现

4. **Platform Builders** - 平台构建器实现
   - WindowsBuilder - Windows平台构建
   - LinuxBuilder - Linux平台构建
   - macOSBuilder - macOS平台构建

## 构建流程

1. **准备阶段（Prepare）**
   - 验证构建选项
   - 创建临时和输出目录
   - 初始化平台构建器

2. **场景构建（BuildScenes）**
   - 验证场景文件
   - 序列化场景数据
   - 优化场景结构

3. **资源构建（BuildAssets）**
   - 收集资源引用
   - 打包资源
   - 压缩资源（可选）

4. **脚本构建（BuildScripts）**
   - 编译C#脚本
   - 生成脚本元数据
   - 链接脚本库

5. **打包阶段（Package）**
   - 复制可执行文件
   - 复制依赖库
   - 复制资源文件
   - 生成启动配置
   - 平台特定最终化

## 使用示例

```cpp
#include "Engine/Build/BuildPipeline.h"
#include "Engine/Build/BuildOptions.h"

using namespace Engine::Build;

// 创建构建选项
BuildOptions options;
options.target = BuildTarget::Windows;
options.architecture = BuildArchitecture::x86_64;
options.productName = "MyGame";
options.companyName = "MyCompany";
options.version = "1.0.0";
options.outputPath = "Builds/Windows/MyGame";

// 添加场景
options.scenes.push_back("Assets/Scenes/Main.scene");
options.scenes.push_back("Assets/Scenes/Menu.scene");

// 设置构建选项
options.developmentBuild = true;
options.scriptDebugging = true;
options.compression = CompressionType::Default;

// 创建构建管道
BuildPipeline pipeline;

// 设置进度回调
pipeline.SetProgressCallback([](const std::string& step, float progress) {
    std::cout << step << ": " << (progress * 100.0f) << "%\n";
});

// 执行构建
BuildResult result = pipeline.Build(options);

if (result.success) {
    std::cout << "Build succeeded! Output: " << result.outputPath << "\n";
} else {
    std::cerr << "Build failed: " << result.errorMessage << "\n";
}
```

## 平台特定输出结构

### Windows
```
MyGame/
  MyGame.exe
  Data/
  Scenes/
  Dependencies/
  config.json
  MyGame.exe.manifest
  icon.ico
```

### Linux
```
MyGame/
  MyGame
  Data/
  Scenes/
  lib/
  config.json
  MyGame.desktop
```

### macOS
```
MyGame.app/
  Contents/
    MacOS/
      MyGame
    Resources/
      Data/
      Scenes/
      config.json
      Info.plist
    Frameworks/
```

## 当前实现状态

### 已完成
- ✅ 构建选项配置系统
- ✅ 构建管道核心流程
- ✅ Windows平台构建器（最小可用）
- ✅ Linux平台构建器（最小可用）
- ✅ macOS平台构建器（最小可用）
- ✅ 进度回调和错误处理

### 待实现（未来扩展）
- ⏳ 实际场景序列化
- ⏳ 资源打包和压缩
- ⏳ 脚本编译集成（Mono/IL2CPP）
- ⏳ 依赖库自动检测和复制
- ⏳ 代码签名（macOS/Windows）
- ⏳ 安装包生成（DEB/RPM/DMG/MSI）

## 注意事项

1. **平台解耦**：构建系统不依赖渲染或UI实现，只依赖平台抽象层
2. **最小可用**：当前实现提供最小可用的构建流程，实际场景序列化和资源打包需要后续集成
3. **可扩展性**：通过IPlatformBuilder接口可以轻松添加新平台支持
