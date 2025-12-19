# Scripting Module

Unity 风格 C# 脚本系统的 C++ 桥接层，提供生命周期调度和时间管理功能。

## 概述

Scripting 模块是 C# 脚本层和 C++ 引擎核心之间的桥梁，负责：

1. **生命周期调度** - 管理 MonoBehaviour 生命周期方法调用
2. **时间管理** - 同步游戏时间到 C# Time 类
3. **固定更新** - 管理固定时间步更新逻辑

## 架构

```
C++ Engine
    ↓
Scene (生命周期调用点)
    ↓
ScriptingBridge (P/Invoke 接口)
    ↓
C# LifecycleScheduler
    ↓
MonoBehaviour (用户脚本)
```

## 模块组件

### ScriptingBridge

**文件**: `ScriptingBridge.h`, `ScriptingBridge.cpp`

提供 C 风格导出函数供 P/Invoke 调用：

- `MonoBehaviour_IsDestroyed()` - 检查组件是否已销毁
- `Time_Update()` - 更新时间值

生命周期调度方法（待 Mono/.NET 集成）：

- `InitializeComponents()` - 初始化脚本（Awake + OnEnable）
- `StartComponents()` - 启动脚本（Start）
- `FixedUpdateComponents()` - 固定更新（FixedUpdate）
- `UpdateComponents()` - 每帧更新（Update）
- `LateUpdateComponents()` - 延迟更新（LateUpdate）
- `OnGUIComponents()` - GUI 渲染（OnGUI）
- `DestroyComponents()` - 销毁组件（OnDestroy）

### TimeManager

**文件**: `TimeManager.h`, `TimeManager.cpp`

管理游戏时间值，同步到 C# Time 类：

- `Update()` - 更新时间值（每帧调用）
- `Reset()` - 重置时间值
- `GetTimeScale()` / `SetTimeScale()` - 时间缩放
- `GetFixedDeltaTime()` / `SetFixedDeltaTime()` - 固定时间步

### FixedUpdateManager

**文件**: `FixedUpdateManager.h`, `FixedUpdateManager.cpp`

管理固定时间步更新逻辑：

- `Initialize()` - 初始化固定更新管理器
- `Update()` - 更新固定时间步逻辑（返回是否应执行 FixedUpdate）
- `GetFixedDeltaTime()` / `SetFixedDeltaTime()` - 固定时间步配置
- `GetMaxTimestep()` / `SetMaxTimestep()` - 最大时间步限制

## 使用示例

### 场景加载

```cpp
#include "Engine/Core/Scene/Scene.h"
#include "Engine/Scripting/ScriptingBridge.h"

Scene* scene = new Scene("MyScene");
GameObject* obj = scene->CreateGameObject("MyObject");
// ... 添加 C# 组件 ...

// 初始化脚本（Awake + OnEnable）
scene->InitializeScripts();

// 启动场景（Start）
scene->Start();
```

### 游戏循环

```cpp
#include "Engine/Scripting/TimeManager.h"
#include "Engine/Scripting/FixedUpdateManager.h"

// 初始化固定更新管理器
FixedUpdateManager::Initialize(0.02f); // 50Hz

double lastTime = GetPlatformTime();

while (running) {
    double currentTime = GetPlatformTime();
    float deltaTime = static_cast<float>(currentTime - lastTime);
    lastTime = currentTime;
    
    // 更新时间
    TimeManager::Update(deltaTime, static_cast<float>(currentTime));
    
    // 固定时间步更新
    while (FixedUpdateManager::Update(deltaTime)) {
        scene->FixedUpdate(FixedUpdateManager::GetFixedDeltaTime());
    }
    
    // 每帧更新
    scene->Update(deltaTime);
    scene->LateUpdate(deltaTime);
    scene->OnGUI(); // OnGUI + 组件销毁
    
    Render();
}
```

## 构建

Scripting 模块会自动包含在引擎构建中：

```bash
cmake -B build -S .
cmake --build build
```

## 依赖

- **EngineCore** - 核心引擎库（Scene, GameObject, Component）

## 待完成工作

### 1. Mono/.NET 运行时集成 ⚠️

当前 `ScriptingBridge.cpp` 中的方法是占位符。需要：

- [ ] 集成 Mono 或 .NET Hosting API
- [ ] 实现 C# 静态方法调用
- [ ] 实现参数和返回值转换
- [ ] 实现异常处理

### 2. 组件销毁检查 ⚠️

- [ ] 在 GameObject/Component 中添加销毁标志
- [ ] 实现 `IsMonoBehaviourDestroyed()` 检查逻辑
- [ ] 确保 C# 端能正确检测到 C++ 端销毁

### 3. P/Invoke 导出 ⚠️

- [ ] 确保导出函数正确链接（Windows: `__declspec(dllexport)`, Linux/macOS: 默认导出）
- [ ] 测试 P/Invoke 调用

## 相关文档

- `docs/scripting_lifecycle_system.md` - 生命周期系统设计文档
- `docs/cpp_integration_guide.md` - C++ 端集成指南
- `docs/scripting_implementation_summary.md` - 实现总结

## 文件清单

- `ScriptingBridge.h` - 脚本桥接层头文件
- `ScriptingBridge.cpp` - 脚本桥接层实现
- `TimeManager.h` - 时间管理器头文件
- `TimeManager.cpp` - 时间管理器实现
- `FixedUpdateManager.h` - 固定更新管理器头文件
- `FixedUpdateManager.cpp` - 固定更新管理器实现
- `CMakeLists.txt` - 构建配置
- `README.md` - 本文件
