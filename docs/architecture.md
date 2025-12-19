# 架构设计文档

## 1. 架构概览

本引擎采用**分层架构**设计，核心原则：
- **C++核心引擎层**：高性能底层实现
- **C#脚本层**：Unity风格API，开发者友好
- **渲染抽象层**：多后端支持（OpenGL/Vulkan/DirectX）
- **平台抽象层**：跨平台支持（Windows/Linux/macOS）

## 2. 系统分层与边界

### 2.1 应用层（C# Scripts Layer）

**职责边界**：
- Unity风格API实现
- 脚本生命周期管理
- 组件系统封装
- GameObject管理接口

**依赖方向**：
- ✅ 依赖：Core Layer（通过P/Invoke或C++/CLI）
- ❌ 禁止：直接访问Systems Layer
- ❌ 禁止：直接访问Render Layer
- ❌ 禁止：直接访问Platform Layer

**关键模块**：
- `Scripts/Engine/` - 引擎API绑定
- `Scripts/Components/` - 组件脚本
- `Scripts/Runtime/` - 运行时系统

### 2.2 核心引擎层（C++ Core Layer）

**职责边界**：
- ECS系统实现
- 场景管理
- GameObject系统
- 组件基类
- 双精度数学库
- 资源管理核心

**依赖方向**：
- ✅ 依赖：Systems Layer（渲染、物理、音频、输入）
- ✅ 依赖：Platform Layer（平台抽象）
- ❌ 禁止：依赖UI Layer
- ❌ 禁止：依赖Build System

**关键模块**：
- `Engine/Core/Math/` - 双精度数学库（独立，无外部依赖）
- `Engine/Core/ECS/` - ECS框架（依赖Math）
- `Engine/Core/Scene/` - 场景管理（依赖ECS）
- `Engine/Core/GameObject/` - GameObject系统（依赖ECS、Scene）
- `Engine/Core/Component/` - 组件基类（依赖ECS）
- `Engine/Asset/` - 资源管理（依赖Platform Layer）

### 2.3 系统模块层（C++ Systems Layer）

**职责边界**：
- 渲染系统
- 物理系统
- 音频系统
- 输入系统

**依赖方向**：
- ✅ 依赖：Core Layer（ECS、Scene、GameObject）
- ✅ 依赖：Render Layer（渲染系统）
- ✅ 依赖：Platform Layer（输入系统、音频系统）
- ❌ 禁止：系统间直接依赖（通过Core Layer通信）
- ❌ 禁止：依赖UI Layer

**关键模块**：
- `Engine/Systems/Rendering/` - 渲染系统（依赖Render Layer）
- `Engine/Systems/Physics/` - 物理系统（依赖Core Layer）
- `Engine/Systems/Audio/` - 音频系统（依赖Platform Layer）
- `Engine/Systems/Input/` - 输入系统（依赖Platform Layer）

### 2.4 渲染抽象层（Render Abstraction Layer）

**职责边界**：
- 渲染API抽象接口
- 多后端实现（OpenGL/Vulkan/DirectX）
- 渲染资源抽象（Texture、Buffer、Shader）
- 渲染命令缓冲

**依赖方向**：
- ✅ 依赖：Platform Layer（窗口、上下文创建）
- ❌ 禁止：依赖Core Layer
- ❌ 禁止：依赖Systems Layer
- ❌ 禁止：依赖UI Layer

**关键模块**：
- `Engine/Renderer/RenderAPI.h` - 渲染API接口（纯接口定义）
- `Engine/Renderer/OpenGL/` - OpenGL实现
- `Engine/Renderer/Vulkan/` - Vulkan实现
- `Engine/Renderer/DirectX/` - DirectX实现

### 2.5 平台抽象层（Platform Abstraction Layer）

**职责边界**：
- 窗口管理
- 文件系统
- 线程管理
- 时间管理
- 系统信息查询

**依赖方向**：
- ❌ 禁止：依赖任何其他层（最底层）
- ✅ 提供：接口给所有上层使用

**关键模块**：
- `Engine/Platform/IPlatform.h` - 平台抽象接口
- `Engine/Platform/Windows/` - Windows实现
- `Engine/Platform/Linux/` - Linux实现
- `Engine/Platform/macOS/` - macOS实现

### 2.6 UI层（UI Layer）

**职责边界**：
- ImGui集成
- 编辑器工具
- Build Settings面板
- 编辑器窗口系统

**依赖方向**：
- ✅ 依赖：Core Layer（访问场景、GameObject）
- ✅ 依赖：Render Layer（ImGui渲染）
- ✅ 依赖：Build System（构建功能）
- ❌ 禁止：依赖Systems Layer（通过Core Layer间接访问）

**关键模块**：
- `Engine/UI/ImGuiIntegration/` - ImGui集成
- `Engine/UI/Editor/` - 编辑器工具
- `Engine/UI/Editor/BuildSettings/` - Build Settings面板

### 2.7 构建系统（Build System）

**职责边界**：
- 构建管道
- 资源打包（AssetBundle）
- 平台构建器
- 场景序列化

**依赖方向**：
- ✅ 依赖：Core Layer（场景、资源）
- ✅ 依赖：Platform Layer（文件系统）
- ❌ 禁止：依赖Systems Layer
- ❌ 禁止：依赖UI Layer（UI Layer可以调用Build System）

**关键模块**：
- `Engine/Build/BuildPipeline.h` - 构建管道
- `Engine/Build/AssetBundler.h` - 资源打包
- `Engine/Build/PlatformBuilder.h` - 平台构建器基类

## 3. 模块依赖关系图

```
┌─────────────────────────────────────────────────────────┐
│              Application Layer (C#)                     │
│  Scripts/Engine, Scripts/Components, Scripts/Runtime   │
└────────────────────┬────────────────────────────────────┘
                     │ P/Invoke / C++/CLI
                     ▼
┌─────────────────────────────────────────────────────────┐
│              Core Layer (C++)                           │
│  ECS, Scene, GameObject, Component, Math, Asset        │
└──────┬──────────────┬──────────────┬───────────────────┘
       │              │              │
       ▼              ▼              ▼
┌─────────────┐ ┌─────────────┐ ┌─────────────┐
│  Systems    │ │    UI       │ │   Build     │
│  Layer      │ │   Layer     │ │   System    │
└──────┬──────┘ └──────┬──────┘ └──────┬──────┘
       │               │               │
       ▼               ▼               ▼
┌─────────────────────────────────────────────────────────┐
│         Render Abstraction Layer                       │
│  RenderAPI, OpenGL, Vulkan, DirectX                    │
└────────────────────┬────────────────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────────────────┐
│         Platform Abstraction Layer                     │
│  IPlatform, Windows, Linux, macOS                     │
└─────────────────────────────────────────────────────────┘
```

## 4. 关键接口定义

### 4.1 Core Layer接口

**ECS接口**：
```cpp
// Engine/Core/ECS/World.h
class World {
public:
    Entity CreateEntity();
    void DestroyEntity(Entity entity);
    template<typename T> void AddComponent(Entity entity, const T& component);
    template<typename T> T& GetComponent(Entity entity);
    template<typename T> void RemoveComponent(Entity entity);
};
```

**Scene接口**：
```cpp
// Engine/Core/Scene/Scene.h
class Scene {
public:
    GameObject* CreateGameObject(const std::string& name);
    void DestroyGameObject(GameObject* obj);
    GameObject* FindGameObject(const std::string& name);
    void Load();
    void Unload();
};
```

**GameObject接口**：
```cpp
// Engine/Core/GameObject/GameObject.h
class GameObject {
public:
    Transform* GetTransform();
    template<typename T> T* AddComponent();
    template<typename T> T* GetComponent();
    void SetActive(bool active);
    bool IsActive() const;
};
```

### 4.2 Render Layer接口

**RenderAPI接口**：
```cpp
// Engine/Renderer/RenderAPI.h
class IRenderAPI {
public:
    virtual void Initialize() = 0;
    virtual void Shutdown() = 0;
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void Clear(const Color& color) = 0;
    virtual void DrawMesh(const Mesh& mesh, const Material& material) = 0;
    virtual void SetViewport(int x, int y, int width, int height) = 0;
};
```

### 4.3 Platform Layer接口

**IPlatform接口**：
```cpp
// Engine/Platform/IPlatform.h
class IPlatform {
public:
    virtual WindowHandle CreateWindow(const WindowDesc& desc) = 0;
    virtual void DestroyWindow(WindowHandle handle) = 0;
    virtual void PollEvents() = 0;
    virtual std::string GetPersistentDataPath() = 0;
    virtual double GetTime() = 0;
};
```

## 5. 数据流与通信

### 5.1 C#到C++通信

**通信方式**：
- P/Invoke（推荐）：性能好，跨平台
- C++/CLI（Windows专用）：类型安全，但仅Windows

**通信边界**：
- C#层只能通过预定义的API接口访问C++层
- 禁止C#直接操作C++内存（通过句柄/ID传递）

### 5.2 系统间通信

**ECS事件系统**：
- 组件变更事件
- 实体创建/销毁事件
- 系统更新事件

**消息总线**（可选）：
- 解耦系统间通信
- 事件驱动架构

## 6. 内存管理策略

### 6.1 C++层内存管理

- **ECS组件**：使用内存池（连续内存，缓存友好）
- **GameObject**：使用对象池（减少分配）
- **资源**：引用计数（自动释放）

### 6.2 C#层内存管理

- 由.NET运行时管理（GC）
- C++对象通过句柄引用（避免GC压力）

## 7. 线程模型

### 7.1 主线程

- 渲染系统（必须在主线程）
- UI系统（必须在主线程）
- 场景更新（主线程）

### 7.2 工作线程

- 资源加载（异步）
- 物理计算（可选，需同步）
- 资源打包（构建时）

## 8. 扩展性设计

### 8.1 插件系统

- 系统模块可插拔（通过接口）
- 渲染后端可插拔（通过RenderAPI接口）
- 平台实现可插拔（通过IPlatform接口）

### 8.2 自定义组件

- C#组件：通过MonoBehaviour继承
- C++组件：通过Component基类继承
- 自动注册到ECS系统

## 9. 性能约束

### 9.1 双精度数学库

- 所有Transform计算使用double
- 渲染时转换为float（仅在最终投影时）
- 物理引擎配置为双精度模式

### 9.2 ECS性能

- 组件数据连续存储（SoA布局）
- 系统批量处理（避免单实体循环）
- 查询优化（位掩码过滤）

## 10. 禁止事项

### 10.1 跨层直接访问

- ❌ Application Layer不能直接访问Systems Layer
- ❌ Systems Layer不能直接访问UI Layer
- ❌ Render Layer不能依赖Core Layer

### 10.2 循环依赖

- ❌ Core Layer不能依赖Systems Layer
- ❌ Platform Layer不能依赖任何其他层

### 10.3 平台特定代码泄露

- ❌ 上层代码不能包含平台特定实现
- ❌ 所有平台差异通过Platform Layer抽象

## 11. 测试策略

### 11.1 单元测试

- Math库：独立测试（无依赖）
- ECS系统：独立测试（依赖Math）
- Platform Layer：平台特定测试

### 11.2 集成测试

- Core Layer集成测试
- Systems Layer集成测试
- C#绑定层集成测试

### 11.3 性能测试

- ECS性能基准测试
- 渲染性能测试
- 双精度数学库性能测试

