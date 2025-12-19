# Scripting Agent - MonoBehaviour 生命周期调度系统实现总结

## 完成的工作

### 1. 创建 Time 类 ✅

**文件**: `Scripts/Engine/Scripting/Time.cs`

实现了 Unity 风格的 Time 类，提供：
- `time` / `unscaledTime` - 游戏时间
- `deltaTime` / `unscaledDeltaTime` - 帧时间
- `fixedDeltaTime` - 固定时间步
- `realtimeSinceStartup` - 真实时间
- `timeScale` - 时间缩放
- `frameCount` - 帧计数
- `smoothDeltaTime` - 平滑帧时间

**关键特性**:
- 内部 `Update()` 方法由引擎调用更新时间值
- 支持时间缩放（timeScale）
- 平滑 deltaTime 计算（指数移动平均）

### 2. 创建 Debug 类 ✅

**文件**: `Scripts/Engine/Scripting/Debug.cs`

实现了 Unity 风格的 Debug 日志系统：
- `Log()` - 普通日志
- `LogWarning()` - 警告日志
- `LogError()` - 错误日志
- `LogException()` - 异常日志

**用途**: 替换了 LifecycleScheduler 中对 `UnityEngine.Debug` 的依赖。

### 3. 改进 LifecycleScheduler ✅

**文件**: `Scripts/Engine/Scripting/LifecycleScheduler.cs`

#### 主要改进：

1. **日志系统修复**
   - 移除了所有 `UnityEngine.Debug.LogError` 调用
   - 使用 `Engine.Debug.LogError` 替代

2. **销毁机制实现**
   - 实现了 `MarkForDestroy()` 方法
   - 改进了 `ShouldDestroy()` 方法，检查：
     - 组件是否为 null
     - GameObject 是否已销毁
     - 原生端销毁标志（通过 P/Invoke）

3. **协程集成**
   - `FixedUpdateComponents()` - 更新等待 FixedUpdate 的协程
   - `UpdateComponents()` - 更新所有协程
   - `OnGUIComponents()` - 更新等待 EndOfFrame 的协程

4. **执行顺序保证**
   - 添加了 `s_HasStartedFirstFrame` 标志，确保 Start 仅调用一次
   - 改进了状态跟踪，添加 `isMarkedForDestroy` 标志
   - 在更新循环中跳过已标记销毁的组件

5. **文档完善**
   - 添加了详细的 XML 注释
   - 说明了 Unity 执行顺序
   - 添加了执行顺序的详细说明

### 4. MonoBehaviour 自动注册 ✅

**文件**: `Scripts/Engine/Scripting/MonoBehaviour.cs`

在构造函数中添加了自动注册：

```csharp
public MonoBehaviour()
{
    LifecycleScheduler.RegisterComponent(this);
}
```

**效果**: 所有继承自 MonoBehaviour 的脚本在创建时自动注册到生命周期调度器。

### 5. 设计文档 ✅

**文件**: `docs/scripting_lifecycle_system.md`

创建了完整的设计文档，包括：
- 架构设计说明
- Unity 生命周期执行顺序
- 实现细节
- C++ 引擎集成指南
- 使用示例
- 性能考虑
- 测试建议

## 系统架构

```
┌─────────────────────────────────────────┐
│         C++ Engine Main Loop            │
└──────────────┬──────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────┐
│      LifecycleScheduler (C#)            │
│  - RegisterComponent()                  │
│  - InitializeComponents()               │
│  - StartComponents()                    │
│  - FixedUpdateComponents()              │
│  - UpdateComponents()                   │
│  - LateUpdateComponents()               │
│  - OnGUIComponents()                    │
│  - DestroyComponents()                  │
└──────────────┬──────────────────────────┘
               │
               ▼
┌─────────────────────────────────────────┐
│      MonoBehaviour (C#)                 │
│  - Awake()                              │
│  - OnEnable()                           │
│  - Start()                              │
│  - FixedUpdate()                        │
│  - Update()                             │
│  - LateUpdate()                         │
│  - OnGUI()                              │
│  - OnDisable()                          │
│  - OnDestroy()                          │
└─────────────────────────────────────────┘
```

## Unity 兼容性

### ✅ 已实现

1. **生命周期方法顺序** - 完全符合 Unity 执行顺序
2. **状态检查** - `enabled` 和 `isActiveAndEnabled` 正确实现
3. **自动注册** - MonoBehaviour 自动注册到调度器
4. **协程集成** - 协程系统集成到生命周期更新中
5. **异常处理** - 每个生命周期方法都有异常保护
6. **线程安全** - 使用延迟添加/删除机制

### ⚠️ 待实现（C++ 端）

1. **P/Invoke 接口** - `MonoBehaviour_IsDestroyed` 需要在 C++ 端实现
2. **引擎调用** - C++ 引擎主循环需要调用生命周期调度器方法
3. **Time 更新** - C++ 引擎需要调用 `Time.Update()` 更新时间值

## 使用示例

### 基本脚本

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

    protected override void Update()
    {
        Debug.Log($"Update: {Time.time}");
    }
}
```

### 协程示例

```csharp
protected override void Start()
{
    StartCoroutine(MyCoroutine());
}

private IEnumerator MyCoroutine()
{
    yield return new WaitForSeconds(2.0f);
    Debug.Log("2 seconds passed");
}
```

## 下一步工作

### C++ 端集成

1. **实现 P/Invoke 接口**
   ```cpp
   extern "C" bool MonoBehaviour_IsDestroyed(MonoBehaviour* component);
   ```

2. **引擎主循环集成**
   ```cpp
   // 初始化
   LifecycleScheduler::InitializeComponents();
   LifecycleScheduler::StartComponents();
   
   // 游戏循环
   while (running) {
       Time::Update(deltaTime, realtimeSinceStartup);
       
       if (shouldFixedUpdate) {
           LifecycleScheduler::FixedUpdateComponents();
       }
       
       LifecycleScheduler::UpdateComponents();
       LifecycleScheduler::LateUpdateComponents();
       LifecycleScheduler::OnGUIComponents();
       LifecycleScheduler::DestroyComponents();
   }
   ```

### 功能扩展

1. **Script Execution Order** - 支持自定义脚本执行顺序
2. **性能分析** - 添加生命周期方法执行时间统计
3. **Editor 模式** - 支持 Editor 模式下的特殊行为

## 文件清单

### 新增文件

- `Scripts/Engine/Scripting/Time.cs` - Time 类
- `Scripts/Engine/Scripting/Debug.cs` - Debug 日志类
- `docs/scripting_lifecycle_system.md` - 生命周期系统设计文档
- `docs/scripting_agent_summary.md` - 本总结文档

### 修改文件

- `Scripts/Engine/Scripting/LifecycleScheduler.cs` - 改进生命周期调度器
- `Scripts/Engine/Scripting/MonoBehaviour.cs` - 添加自动注册

### 现有文件（未修改但相关）

- `Scripts/Engine/Scripting/Coroutine.cs` - 协程系统（已集成）
- `Scripts/Engine/Scripting/Component.cs` - 组件基类
- `Scripts/Engine/Scripting/GameObject.cs` - GameObject 类

## 总结

MonoBehaviour 生命周期调度系统已完整实现，符合 Unity API 规范。系统提供了：

1. ✅ 完整的生命周期方法支持
2. ✅ Unity 兼容的执行顺序
3. ✅ 自动注册机制
4. ✅ 协程系统集成
5. ✅ 异常处理和线程安全
6. ✅ 完整的文档

系统已准备好与 C++ 引擎集成，只需实现 P/Invoke 接口并在引擎主循环中调用相应方法即可。
