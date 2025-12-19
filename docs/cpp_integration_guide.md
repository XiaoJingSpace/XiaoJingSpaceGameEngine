# C++ 端生命周期调度系统集成指南

## 概述

本文档说明如何在 C++ 引擎端集成 C# MonoBehaviour 生命周期调度系统。

## 架构

```
C++ Engine Main Loop
    ↓
Scene::Update() / FixedUpdate() / LateUpdate() / OnGUI()
    ↓
ScriptingBridge::UpdateComponents() / FixedUpdateComponents() / etc.
    ↓
P/Invoke → C# LifecycleScheduler
    ↓
MonoBehaviour.InternalUpdate() / InternalFixedUpdate() / etc.
    ↓
MonoBehaviour.Update() / FixedUpdate() / etc. (用户代码)
```

## 文件结构

### C++ 端文件

- `Engine/Scripting/ScriptingBridge.h` - 脚本桥接层头文件
- `Engine/Scripting/ScriptingBridge.cpp` - 脚本桥接层实现
- `Engine/Scripting/TimeManager.h` - 时间管理器
- `Engine/Scripting/TimeManager.cpp` - 时间管理器实现
- `Engine/Scripting/FixedUpdateManager.h` - 固定更新管理器
- `Engine/Scripting/FixedUpdateManager.cpp` - 固定更新管理器实现

### C# 端文件

- `Scripts/Engine/Scripting/LifecycleScheduler.cs` - 生命周期调度器
- `Scripts/Engine/Scripting/Time.cs` - Time 类
- `Scripts/Engine/Scripting/MonoBehaviour.cs` - MonoBehaviour 基类

## 集成步骤

### 1. 场景加载时

```cpp
// 加载场景后，创建所有 GameObject 和组件
Scene* scene = new Scene("MyScene");
GameObject* obj = scene->CreateGameObject("MyObject");
// ... 添加组件 ...

// 初始化 C# 脚本（调用 Awake + OnEnable）
scene->InitializeScripts();

// 启动场景（调用 Start）
scene->Start();
```

### 2. 游戏主循环

```cpp
#include "Engine/Scripting/TimeManager.h"
#include "Engine/Scripting/FixedUpdateManager.h"

// 初始化固定更新管理器
FixedUpdateManager::Initialize(0.02f); // 50Hz

// 获取平台时间接口
auto platform = PlatformManager::GetInstance()->GetPlatform();
double lastTime = platform->GetTime();

while (running) {
    // 计算 deltaTime
    double currentTime = platform->GetTime();
    float deltaTime = static_cast<float>(currentTime - lastTime);
    lastTime = currentTime;
    
    // 更新时间管理器（这会调用 C# Time.Update）
    TimeManager::Update(deltaTime, static_cast<float>(currentTime));
    
    // 固定时间步更新（物理）
    while (FixedUpdateManager::Update(deltaTime)) {
        scene->FixedUpdate(FixedUpdateManager::GetFixedDeltaTime());
    }
    
    // 每帧更新
    scene->Update(deltaTime);
    
    // 延迟更新
    scene->LateUpdate(deltaTime);
    
    // GUI 渲染
    scene->OnGUI(); // 这会调用 OnGUI 并处理组件销毁
    
    // 渲染
    // ...
}
```

## P/Invoke 接口

### C++ 端导出函数

```cpp
// ScriptingBridge.cpp
extern "C" {
    bool MonoBehaviour_IsDestroyed(void* componentPtr);
    void Time_Update(float deltaTime, float realtimeSinceStartup);
}
```

### C# 端 P/Invoke 声明

```csharp
// LifecycleScheduler.cs
[DllImport("GameEngine", EntryPoint = "MonoBehaviour_IsDestroyed")]
private static extern bool IsDestroyedNative(MonoBehaviour component);

// Time.cs
[DllImport("GameEngine", EntryPoint = "Time_Update")]
internal static extern void UpdateNative(float deltaTime, float realtimeSinceStartup);
```

## 实现细节

### ScriptingBridge 实现

当前 `ScriptingBridge.cpp` 中的方法是占位符实现。当集成 Mono/.NET 运行时后，需要：

1. **调用 C# 方法**：使用 Mono API 或 .NET Hosting API 调用 C# 静态方法
2. **参数传递**：正确传递参数类型
3. **异常处理**：捕获 C# 异常并转换为 C++ 异常

示例（使用 Mono API）：

```cpp
void ScriptingBridge::UpdateComponents() {
    MonoDomain* domain = mono_domain_get();
    MonoMethod* method = mono_class_get_method_from_name(
        mono_class_from_name(domain, "Engine", "LifecycleScheduler"),
        "UpdateComponents",
        0
    );
    
    if (method) {
        MonoObject* exception = nullptr;
        mono_runtime_invoke(method, nullptr, nullptr, &exception);
        if (exception) {
            // 处理异常
        }
    }
}
```

### Time 更新

`TimeManager::Update()` 会调用 `ScriptingBridge::UpdateTime()`，后者通过 P/Invoke 调用 C# `Time.Update()`。

### FixedUpdate 机制

`FixedUpdateManager` 使用累加器模式确保固定时间步：

1. 每帧将 `deltaTime` 累加到 `accumulator`
2. 当 `accumulator >= fixedDeltaTime` 时，执行一次 `FixedUpdate`
3. 从 `accumulator` 中减去 `fixedDeltaTime`
4. 如果 `deltaTime` 过大，限制最大时间步以防止"死亡螺旋"

## 待完成工作

### 1. Mono/.NET 运行时集成

- [ ] 集成 Mono 或 .NET Hosting API
- [ ] 实现 C# 方法调用
- [ ] 实现参数和返回值转换
- [ ] 实现异常处理

### 2. 组件销毁检查

- [ ] 在 GameObject/Component 中添加销毁标志
- [ ] 实现 `IsMonoBehaviourDestroyed()` 检查逻辑
- [ ] 确保 C# 端能正确检测到 C++ 端销毁

### 3. 时间同步

- [ ] 确保 C++ 和 C# 时间值同步
- [ ] 实现时间缩放（timeScale）
- [ ] 实现固定时间步配置

### 4. 测试

- [ ] 单元测试：生命周期方法调用顺序
- [ ] 集成测试：C++ 和 C# 交互
- [ ] 性能测试：大量 MonoBehaviour 的性能

## 使用示例

### C++ 端

```cpp
#include "Engine/Core/Scene/Scene.h"
#include "Engine/Scripting/TimeManager.h"
#include "Engine/Scripting/FixedUpdateManager.h"

void GameLoop() {
    Scene* scene = LoadScene("MainScene");
    
    // 初始化脚本
    scene->InitializeScripts();
    scene->Start();
    
    FixedUpdateManager::Initialize(0.02f);
    double lastTime = GetPlatformTime();
    
    while (running) {
        double currentTime = GetPlatformTime();
        float deltaTime = static_cast<float>(currentTime - lastTime);
        lastTime = currentTime;
        
        TimeManager::Update(deltaTime, static_cast<float>(currentTime));
        
        while (FixedUpdateManager::Update(deltaTime)) {
            scene->FixedUpdate(FixedUpdateManager::GetFixedDeltaTime());
        }
        
        scene->Update(deltaTime);
        scene->LateUpdate(deltaTime);
        scene->OnGUI();
        
        Render();
    }
}
```

### C# 端

```csharp
using Engine;

public class MyScript : MonoBehaviour
{
    protected override void Awake()
    {
        Debug.Log("Awake called");
    }
    
    protected override void Start()
    {
        Debug.Log("Start called");
    }
    
    protected override void FixedUpdate()
    {
        // 物理更新
    }
    
    protected override void Update()
    {
        Debug.Log($"Time: {Time.time}");
    }
}
```

## 注意事项

1. **执行顺序**：确保 `InitializeScripts()` 在 `Start()` 之前调用
2. **时间同步**：每帧必须调用 `TimeManager::Update()` 更新时间值
3. **固定时间步**：使用 `FixedUpdateManager` 确保物理更新的一致性
4. **组件销毁**：在 `OnGUI()` 中处理组件销毁，确保在帧结束时清理
5. **异常处理**：C# 异常不应导致 C++ 端崩溃

## 参考

- [Unity Script Lifecycle](https://docs.unity3d.com/Manual/ExecutionOrder.html)
- [Mono Embedding API](https://www.mono-project.com/docs/advanced/embedding/)
- [.NET Hosting API](https://docs.microsoft.com/en-us/dotnet/core/tutorials/netcore-hosting)
