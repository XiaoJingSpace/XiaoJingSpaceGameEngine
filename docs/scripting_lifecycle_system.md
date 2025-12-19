# MonoBehaviour 生命周期调度系统设计文档

## 概述

本文档描述了 Unity 风格 C# API 兼容层中的 MonoBehaviour 生命周期调度系统。该系统负责管理所有 MonoBehaviour 实例的生命周期方法调用，确保与 Unity 的执行顺序完全一致。

## 架构设计

### 核心组件

1. **LifecycleScheduler** (`Scripts/Engine/Scripting/LifecycleScheduler.cs`)
   - 静态类，管理所有 MonoBehaviour 实例的生命周期
   - 维护组件状态跟踪
   - 按 Unity 执行顺序调用生命周期方法

2. **MonoBehaviour** (`Scripts/Engine/Scripting/MonoBehaviour.cs`)
   - Unity 风格脚本基类
   - 自动注册到 LifecycleScheduler
   - 提供生命周期方法虚函数

3. **Time** (`Scripts/Engine/Scripting/Time.cs`)
   - Unity 风格时间管理
   - 提供 deltaTime、time、realtimeSinceStartup 等属性
   - 支持协程系统

4. **CoroutineManager** (`Scripts/Engine/Scripting/Coroutine.cs`)
   - 协程执行管理器
   - 集成到生命周期调度器中

## Unity 生命周期执行顺序

### 标准执行顺序

```
1. Awake          - 对象创建时调用，仅一次，无论 enabled 状态
2. OnEnable       - 对象启用时调用，在 Awake 之后，每次 enabled=true
3. Start          - 第一帧前调用，仅一次，仅当 enabled=true
4. FixedUpdate    - 固定时间步更新（物理），每 fixedDeltaTime
5. Update         - 每帧更新
6. LateUpdate     - 所有 Update 之后
7. OnGUI          - GUI 渲染（可能多次调用）
8. OnDisable      - 对象禁用时调用
9. OnDestroy      - 对象销毁时调用
```

### 执行流程图

```
对象创建
    ↓
构造函数 → 注册到 LifecycleScheduler
    ↓
InitializeComponents() → Awake (所有组件)
    ↓
InitializeComponents() → OnEnable (enabled 的组件)
    ↓
StartComponents() → Start (enabled 的组件，仅一次)
    ↓
[游戏循环开始]
    ↓
FixedUpdateComponents() → FixedUpdate + 协程更新
    ↓
UpdateComponents() → OnEnable/OnDisable 状态检查 + Update + 协程更新
    ↓
LateUpdateComponents() → LateUpdate
    ↓
OnGUIComponents() → OnGUI + 协程更新（EndOfFrame）
    ↓
DestroyComponents() → OnDisable + OnDestroy (标记销毁的组件)
    ↓
[下一帧]
```

## 实现细节

### 组件状态跟踪

```csharp
private class ComponentState
{
    public MonoBehaviour component;
    public bool hasAwaken = false;        // Awake 是否已调用
    public bool hasStarted = false;       // Start 是否已调用
    public bool wasEnabledLastFrame = false; // 上一帧的 enabled 状态
    public bool isMarkedForDestroy = false; // 是否标记为销毁
}
```

### 自动注册机制

MonoBehaviour 构造函数自动注册：

```csharp
public MonoBehaviour()
{
    LifecycleScheduler.RegisterComponent(this);
}
```

### 线程安全

- 使用 `s_IsUpdating` 标志防止在更新过程中修改列表
- 使用延迟添加/删除机制（`s_ComponentsToAdd`、`s_ComponentsToRemove`）
- 在更新完成后统一处理待处理的变更

### 异常处理

所有生命周期方法调用都包装在 try-catch 中，确保一个组件的异常不会影响其他组件：

```csharp
try
{
    state.component.InternalAwake();
}
catch (Exception e)
{
    Debug.LogError($"Exception in Awake for {state.component.GetType().Name}: {e}");
}
```

### 销毁机制

组件销毁流程：

1. **标记销毁**：调用 `LifecycleScheduler.MarkForDestroy(component)`
2. **检查销毁**：`ShouldDestroy()` 检查组件是否应被销毁
3. **执行销毁**：在 `DestroyComponents()` 中调用 `OnDisable` 和 `OnDestroy`
4. **清理**：从列表中移除组件

## C++ 引擎集成

### P/Invoke 接口

生命周期调度器需要以下 C++ 端接口：

```csharp
[DllImport("GameEngine", EntryPoint = "MonoBehaviour_IsDestroyed")]
private static extern bool IsDestroyedNative(MonoBehaviour component);
```

### 引擎调用点

C++ 引擎主循环应调用以下方法（按顺序）：

```cpp
// 初始化阶段（场景加载时）
LifecycleScheduler::InitializeComponents();

// 第一帧开始前
LifecycleScheduler::StartComponents();

// 游戏循环
while (running) {
    // 固定时间步更新
    if (shouldFixedUpdate) {
        LifecycleScheduler::FixedUpdateComponents();
    }
    
    // 每帧更新
    LifecycleScheduler::UpdateComponents();
    LifecycleScheduler::LateUpdateComponents();
    
    // GUI 渲染
    LifecycleScheduler::OnGUIComponents();
    
    // 销毁标记的组件
    LifecycleScheduler::DestroyComponents();
}
```

## 协程集成

协程系统集成到生命周期调度器中：

- **FixedUpdate**：更新等待 `WaitForFixedUpdate` 的协程
- **Update**：更新所有协程（使用 `Time.deltaTime`）
- **OnGUI**：更新等待 `WaitForEndOfFrame` 的协程

## Unity 兼容性保证

### 执行顺序保证

1. **Awake 保证**：无论 enabled 状态，Awake 都会在对象创建时调用
2. **OnEnable 保证**：在 Awake 之后调用，且每次 enabled 变为 true 时调用
3. **Start 保证**：仅在 enabled=true 时调用，且仅调用一次
4. **Update 保证**：仅在 enabled=true 且 activeInHierarchy=true 时调用

### 状态检查

- `enabled`：组件是否启用
- `isActiveAndEnabled`：组件启用且 GameObject 在层级中激活
- `activeInHierarchy`：GameObject 及其所有父对象都激活

### 差异说明

当前实现与 Unity 的已知差异：

1. **执行顺序**：Unity 有 Script Execution Order 设置，当前实现按注册顺序执行
2. **多线程**：Unity 支持多线程渲染，当前实现为单线程
3. **Editor 模式**：Unity 在 Editor 中有特殊行为，当前实现仅考虑运行时

## 使用示例

### 基本脚本

```csharp
using Engine;

public class MyScript : MonoBehaviour
{
    private int count = 0;

    protected override void Awake()
    {
        Debug.Log("Awake called");
    }

    protected override void OnEnable()
    {
        Debug.Log("OnEnable called");
    }

    protected override void Start()
    {
        Debug.Log("Start called");
    }

    protected override void Update()
    {
        count++;
        if (count > 100)
        {
            enabled = false; // 触发 OnDisable
        }
    }

    protected override void OnDisable()
    {
        Debug.Log("OnDisable called");
    }

    protected override void OnDestroy()
    {
        Debug.Log("OnDestroy called");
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
    Debug.Log("Coroutine started");
    yield return new WaitForSeconds(2.0f);
    Debug.Log("2 seconds passed");
    yield return new WaitForFixedUpdate();
    Debug.Log("After FixedUpdate");
}
```

## 性能考虑

### 优化策略

1. **列表遍历**：使用 `List<T>` 而非 `LinkedList`，提高缓存局部性
2. **状态检查**：缓存 `isActiveAndEnabled` 结果，避免重复计算
3. **延迟处理**：使用延迟添加/删除机制，避免在更新过程中修改列表
4. **空检查**：在循环中检查 `component == null`，避免访问已销毁对象

### 性能指标

- **注册开销**：O(1) 平均时间
- **更新开销**：O(n) 其中 n 为组件数量
- **内存开销**：每个组件约 32 字节（ComponentState）

## 测试建议

### 单元测试

1. **生命周期顺序测试**：验证 Awake → OnEnable → Start 的顺序
2. **状态切换测试**：验证 enabled 状态变化时 OnEnable/OnDisable 的调用
3. **销毁测试**：验证销毁时 OnDisable → OnDestroy 的调用
4. **异常处理测试**：验证一个组件的异常不影响其他组件

### 集成测试

1. **场景加载测试**：验证场景加载时所有组件的初始化
2. **运行时添加测试**：验证运行时添加组件的生命周期
3. **协程测试**：验证协程与生命周期的集成

## 未来改进

1. **Script Execution Order**：支持自定义脚本执行顺序
2. **多线程支持**：支持多线程渲染和更新
3. **性能分析**：添加性能分析工具，监控生命周期方法执行时间
4. **Editor 模式**：支持 Editor 模式下的特殊行为

## 参考

- [Unity Script Lifecycle](https://docs.unity3d.com/Manual/ExecutionOrder.html)
- [Unity MonoBehaviour](https://docs.unity3d.com/ScriptReference/MonoBehaviour.html)
- [Unity Coroutines](https://docs.unity3d.com/Manual/Coroutines.html)
