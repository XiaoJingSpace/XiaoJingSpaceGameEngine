# Unity风格游戏引擎实现方案

## 架构概览

采用分层架构：**C++核心引擎层** + **C#脚本层** + **渲染抽象层**，参考Unity的模块化设计。

```mermaid
graph TB
    subgraph AppLayer["应用层 (C#)"]
        Scripts["脚本系统"]
        Components["组件系统"]
        GameObjects["GameObject管理"]
    end
    
    subgraph CoreLayer["核心引擎层 (C++)"]
        ECS["ECS系统"]
        Scene["场景管理"]
        Asset["资源管理"]
        Math["数学库(双精度)"]
    end
    
    subgraph Systems["系统模块 (C++)"]
        Render["渲染系统"]
        Physics["物理系统"]
        Audio["音频系统"]
        Input["输入系统"]
    end
    
    subgraph UILayer["UI层"]
        ImGui["ImGui集成"]
        Editor["编辑器工具"]
        BuildSettings["Build Settings"]
    end
    
    subgraph RenderLayer["渲染抽象层"]
        RenderAPI["渲染API抽象"]
        OpenGL["OpenGL后端"]
        Vulkan["Vulkan后端"]
        DirectX["DirectX后端"]
    end
    
    subgraph PlatformLayer["平台抽象层"]
        PlatformAPI["平台API接口"]
        Windows["Windows实现"]
        Linux["Linux实现"]
        macOS["macOS实现"]
    end
    
    subgraph BuildSystem["构建系统"]
        BuildPipeline["构建管道"]
        AssetBundles["资源打包"]
        PlatformTargets["平台目标"]
    end
    
    AppLayer --> CoreLayer
    CoreLayer --> Systems
    Systems --> RenderLayer
    Systems --> PlatformLayer
    UILayer --> RenderLayer
    UILayer --> BuildSystem
    RenderLayer --> RenderAPI
    PlatformLayer --> PlatformAPI
    BuildSystem --> PlatformLayer
```

## 项目结构

```
GameEngine/
├── Engine/                    # C++核心引擎
│   ├── Core/                  # 核心系统
│   │   ├── Math/              # 双精度数学库
│   │   ├── ECS/               # 实体组件系统
│   │   ├── Scene/             # 场景管理
│   │   ├── GameObject/        # GameObject系统
│   │   └── Component/         # 组件基类
│   ├── Systems/               # 系统模块
│   │   ├── Rendering/         # 渲染系统
│   │   ├── Physics/           # 物理系统
│   │   ├── Audio/             # 音频系统
│   │   └── Input/             # 输入系统
│   ├── Platform/              # 平台抽象层
│   │   ├── PlatformAPI.h      # 平台API接口
│   │   ├── Windows/           # Windows平台实现
│   │   ├── Linux/             # Linux平台实现
│   │   └── macOS/              # macOS平台实现
│   ├── Renderer/              # 渲染抽象层
│   │   ├── RenderAPI.h        # 渲染API接口
│   │   ├── OpenGL/            # OpenGL实现
│   │   ├── Vulkan/            # Vulkan实现
│   │   └── DirectX/           # DirectX实现
│   ├── UI/                    # UI系统
│   │   ├── ImGuiIntegration/  # ImGui集成
│   │   └── Editor/            # 编辑器工具
│   │       └── BuildSettings/ # 构建设置面板
│   ├── Asset/                 # 资源管理
│   └── Build/                 # 构建系统
│       ├── BuildPipeline.h    # 构建管道
│       ├── AssetBundler.h     # 资源打包
│       └── PlatformBuilder.h  # 平台构建器
├── Scripts/                    # C#脚本层
│   ├── Engine/                # 引擎绑定
│   ├── Components/            # 组件脚本
│   └── Runtime/               # 运行时系统
├── ThirdParty/                 # 第三方库
│   ├── imgui/                 # ImGui源码
│   ├── bullet3/               # Bullet物理引擎
│   └── ...
└── Tools/                      # 工具和编辑器
```

## 核心设计要点

### 1. 双精度坐标系系统

**问题**：传统游戏引擎使用`float`，在大空间（如太空游戏）会出现精度丢失。

**解决方案**：

- 所有位置、旋转、缩放使用`double`
- 实现双精度数学库（Vector3d, Matrix4d, Quaterniond）
- 渲染时使用相对坐标转换（Local-to-World使用double，最终投影到GPU时转换为float）
- 物理引擎配置为双精度模式

**关键文件**：

- `Engine/Core/Math/Vector3d.h` - 双精度向量
- `Engine/Core/Math/Matrix4d.h` - 双精度矩阵
- `Engine/Core/Math/Quaterniond.h` - 双精度四元数
- `Engine/Core/Transform.h` - Transform组件（使用double）

### 2. ECS架构

参考Unity的组件系统，但底层使用ECS提升性能：

**设计**：

- **Entity**: 唯一ID（uint64）
- **Component**: 纯数据（POD结构）
- **System**: 逻辑处理（每帧更新）

**关键文件**：

- `Engine/Core/ECS/Entity.h` - 实体定义
- `Engine/Core/ECS/Component.h` - 组件基类
- `Engine/Core/ECS/System.h` - 系统基类
- `Engine/Core/ECS/World.h` - ECS世界管理

### 3. GameObject系统（Unity风格）

在ECS之上封装Unity风格的GameObject：

**设计**：

- GameObject = Entity + Transform组件
- Component通过反射系统注册
- 支持父子关系（Hierarchy）
- 生命周期管理（Awake, Start, Update, OnDestroy）

**关键文件**：

- `Engine/Core/GameObject/GameObject.h` - GameObject类
- `Engine/Core/Component/Component.h` - 组件基类
- `Engine/Core/Scene/Scene.h` - 场景管理

### 4. 渲染抽象层

支持多后端（OpenGL/Vulkan/DirectX）：

**设计**：

- `IRenderAPI`接口定义
- 各后端实现接口
- 渲染命令缓冲（Command Buffer）
- 资源抽象（Texture, Buffer, Shader）

**关键文件**：

- `Engine/Renderer/RenderAPI.h` - 渲染API接口
- `Engine/Renderer/OpenGL/OpenGLRenderer.h` - OpenGL实现
- `Engine/Renderer/Vulkan/VulkanRenderer.h` - Vulkan实现
- `Engine/Renderer/DirectX/DirectXRenderer.h` - DirectX实现

### 5. Unity Editor界面布局（完全仿Unity）

**设计要求**：界面布局、功能和交互方式与Unity Editor完全一致。

**界面布局**：

```
┌─────────────────────────────────────────────────────────────┐
│ File  Edit  GameObject  Component  Window  Help            │ ← 菜单栏
├─────────────────────────────────────────────────────────────┤
│ [▶] [⏸] [⏹] [⏩] [Layer] [Layout ▼]                      │ ← 工具栏
├──────────┬──────────────────────────┬───────────────────────┤
│          │                          │                       │
│          │                          │  Inspector            │
│          │     Scene View           │  ┌─────────────────┐ │
│          │   (3D场景编辑视图)        │  │ GameObject      │ │
│          │                          │  │ Transform       │ │
│          │  - Gizmo控制             │  │   Position      │ │
│          │  - 相机控制               │  │   Rotation      │ │
│          │  - 选择/移动/旋转/缩放    │  │   Scale         │ │
│          │  - 网格显示               │  │                 │ │
│          │                          │  │ [Add Component] │ │
│          │                          │  └─────────────────┘ │
│          │                          │                       │
│          ├──────────────────────────┤                       │
│          │                          │                       │
│          │     Game View            │                       │
│          │   (游戏运行预览)          │                       │
│          │                          │                       │
│          │  - 分辨率选择             │                       │
│          │  - 缩放控制               │                       │
│          │                          │                       │
│          │                          │                       │
├──────────┴──────────────────────────┴───────────────────────┤
│ Hierarchy              │ Project                            │
│ ┌────────────────────┐ │ ┌───────────────────────────────┐ │
│ │ Main Camera        │ │ │ Assets                       │ │
│ │ Directional Light  │ │ │  ├── Scenes                  │ │
│ │ └─ Cube            │ │ │  ├── Materials               │ │
│ │ └─ Sphere          │ │ │  ├── Textures                │ │
│ │ └─ Plane           │ │ │  ├── Models                  │ │
│ │                     │ │ │  └── Scripts                │ │
│ │ [+ Create]         │ │ │                              │ │
│ └────────────────────┘ │ └───────────────────────────────┘ │
├────────────────────────┴─────────────────────────────────────┤
│ Console                                                      │
│ [Clear] [Collapse] [Clear on Play] [Error Pause]           │
│ [Info] GameObject created                                    │
│ [Warning] Missing reference                                 │
│ [Error] NullReferenceException                              │
└─────────────────────────────────────────────────────────────┘
```

**核心面板实现**：

1. **Scene View（场景视图）**

   - 3D场景渲染和编辑
   - Gizmo工具（移动/旋转/缩放）
   - 相机控制（Orbit/Pan/Zoom）
   - 网格和辅助线显示
   - 对象选择和操作

2. **Game View（游戏视图）**

   - 游戏运行时预览
   - 分辨率选择下拉菜单
   - 缩放控制
   - 全屏切换

3. **Hierarchy（层级面板）**

   - 场景对象树形结构
   - 父子关系显示
   - 右键菜单（Create, Delete, Duplicate等）
   - 拖拽排序
   - 搜索过滤

4. **Inspector（检视面板）**

   - 选中对象属性显示
   - Transform编辑（Position/Rotation/Scale）
   - 组件列表和属性编辑
   - Add Component按钮
   - Remove Component功能
   - 序列化字段编辑

5. **Project（项目面板）**

   - 资源浏览器（文件夹树）
   - 资源预览
   - 资源搜索
   - 右键菜单（Create, Import, Delete等）
   - 资源拖拽到场景

6. **Console（控制台）**

   - 日志输出（Info/Warning/Error）
   - 日志过滤（Clear/Collapse）
   - 错误堆栈显示
   - Clear on Play选项

7. **工具栏**

   - Play/Pause/Stop按钮
   - Step按钮（逐帧调试）
   - Layer下拉菜单
   - Layout下拉菜单（保存/加载布局）

**关键文件**：

- `Engine/UI/Editor/EditorWindow.h` - 编辑器窗口基类
- `Engine/UI/Editor/SceneView.h` - Scene视图实现
- `Engine/UI/Editor/GameView.h` - Game视图实现
- `Engine/UI/Editor/HierarchyPanel.h` - Hierarchy面板
- `Engine/UI/Editor/InspectorPanel.h` - Inspector面板
- `Engine/UI/Editor/ProjectPanel.h` - Project面板
- `Engine/UI/Editor/ConsolePanel.h` - Console面板
- `Engine/UI/Editor/Toolbar.h` - 工具栏
- `Engine/UI/Editor/MenuBar.h` - 菜单栏
- `Engine/UI/Editor/Gizmo.h` - Gizmo工具
- `Engine/UI/ImGuiIntegration/ImGuiRenderer.h` - ImGui渲染器

### 6. C#脚本层（完全兼容Unity API）

**设计要求**：C#脚本API与Unity完全一致，开发者可以直接使用Unity的编程习惯。

**核心API实现**：

#### 6.1 MonoBehaviour生命周期（完全一致）

```csharp
public class MonoBehaviour : Component
{
    // 生命周期方法（按Unity顺序）
    protected virtual void Awake() { }           // 对象创建时调用
    protected virtual void OnEnable() { }        // 对象启用时调用
    protected virtual void Start() { }           // 第一帧前调用
    protected virtual void FixedUpdate() { }     // 固定时间步更新（物理）
    protected virtual void Update() { }          // 每帧更新
    protected virtual void LateUpdate() { }      // 每帧最后更新
    protected virtual void OnGUI() { }          // GUI渲染
    protected virtual void OnDisable() { }       // 对象禁用时调用
    protected virtual void OnDestroy() { }       // 对象销毁时调用
    
    // 物理事件
    protected virtual void OnTriggerEnter(Collider other) { }
    protected virtual void OnTriggerExit(Collider other) { }
    protected virtual void OnTriggerStay(Collider other) { }
    protected virtual void OnCollisionEnter(Collision collision) { }
    protected virtual void OnCollisionExit(Collision collision) { }
    protected virtual void OnCollisionStay(Collision collision) { }
    
    // 协程
    public Coroutine StartCoroutine(IEnumerator routine);
    public void StopCoroutine(Coroutine routine);
    public void StopAllCoroutines();
}
```

#### 6.2 GameObject API（完全一致）

```csharp
public class GameObject : Object
{
    // 属性
    public Transform transform { get; }
    public string name { get; set; }
    public bool activeSelf { get; }
    public bool activeInHierarchy { get; }
    public int layer { get; set; }
    public string tag { get; set; }
    
    // 创建和销毁
    public static GameObject CreatePrimitive(PrimitiveType type);
    public static void Destroy(Object obj, float t = 0.0f);
    public static void DestroyImmediate(Object obj);
    public static void DontDestroyOnLoad(Object target);
    
    // 查找
    public static GameObject Find(string name);
    public static GameObject FindGameObjectWithTag(string tag);
    public static GameObject[] FindGameObjectsWithTag(string tag);
    public static GameObject FindWithTag(string tag);
    
    // 组件操作
    public T GetComponent<T>() where T : Component;
    public Component GetComponent(Type type);
    public T[] GetComponents<T>() where T : Component;
    public T GetComponentInChildren<T>() where T : Component;
    public T[] GetComponentsInChildren<T>() where T : Component;
    public T GetComponentInParent<T>() where T : Component;
    public T AddComponent<T>() where T : Component;
    public Component AddComponent(Type componentType);
    public bool CompareTag(string tag);
    
    // 激活控制
    public void SetActive(bool value);
}
```

#### 6.3 Transform API（完全一致，双精度）

```csharp
public class Transform : Component
{
    // 位置（双精度）
    public Vector3d position { get; set; }
    public Vector3d localPosition { get; set; }
    
    // 旋转
    public Quaterniond rotation { get; set; }
    public Quaterniond localRotation { get; set; }
    public Vector3d eulerAngles { get; set; }
    public Vector3d localEulerAngles { get; set; }
    
    // 缩放
    public Vector3d localScale { get; set; }
    
    // 矩阵
    public Matrix4x4d localToWorldMatrix { get; }
    public Matrix4x4d worldToLocalMatrix { get; }
    
    // 层级关系
    public Transform parent { get; set; }
    public int childCount { get; }
    public Transform GetChild(int index);
    public void SetParent(Transform parent, bool worldPositionStays = true);
    
    // 变换方法
    public void Translate(Vector3d translation, Space relativeTo = Space.Self);
    public void Rotate(Vector3d eulerAngles, Space relativeTo = Space.Self);
    public void RotateAround(Vector3d point, Vector3d axis, double angle);
    public void LookAt(Transform target, Vector3d worldUp);
    public void LookAt(Vector3d worldPosition, Vector3d worldUp);
    
    // 方向向量
    public Vector3d forward { get; set; }
    public Vector3d right { get; set; }
    public Vector3d up { get; set; }
}
```

#### 6.4 Component API（完全一致）

```csharp
public class Component : Object
{
    public GameObject gameObject { get; }
    public Transform transform { get; }
    public string tag { get; set; }
    
    public T GetComponent<T>() where T : Component;
    public T[] GetComponents<T>() where T : Component;
    public T GetComponentInChildren<T>() where T : Component;
    public T GetComponentInParent<T>() where T : Component;
}
```

#### 6.5 Time类（完全一致）

```csharp
public class Time
{
    public static float time { get; }                    // 游戏开始后的时间
    public static float timeSinceLevelLoad { get; }      // 场景加载后的时间
    public static float deltaTime { get; }              // 上一帧到当前帧的时间
    public static float fixedTime { get; }              // FixedUpdate的时间
    public static float fixedDeltaTime { get; set; }     // FixedUpdate的时间间隔
    public static float unscaledTime { get; }           // 未缩放的时间
    public static float unscaledDeltaTime { get; }       // 未缩放的deltaTime
    public static float timeScale { get; set; }         // 时间缩放
    public static int frameCount { get; }               // 帧计数
    public static float realtimeSinceStartup { get; }    // 真实时间
    public static int captureFramerate { get; set; }    // 捕获帧率
}
```

#### 6.6 Input类（完全一致）

```csharp
public class Input
{
    // 键盘输入
    public static bool GetKey(KeyCode key);
    public static bool GetKeyDown(KeyCode key);
    public static bool GetKeyUp(KeyCode key);
    public static bool GetButton(string buttonName);
    public static bool GetButtonDown(string buttonName);
    public static bool GetButtonUp(string buttonName);
    
    // 鼠标输入
    public static bool GetMouseButton(int button);
    public static bool GetMouseButtonDown(int button);
    public static bool GetMouseButtonUp(int button);
    public static Vector3d mousePosition { get; }
    public static Vector3d mouseScrollDelta { get; }
    
    // 输入轴
    public static float GetAxis(string axisName);
    public static float GetAxisRaw(string axisName);
    
    // 触摸输入（移动平台）
    public static bool touchSupported { get; }
    public static int touchCount { get; }
    public static Touch GetTouch(int index);
    public static Touch[] touches { get; }
}
```

#### 6.7 协程系统（完全一致）

```csharp
public class Coroutine : YieldInstruction { }

public abstract class YieldInstruction { }
public class WaitForSeconds : YieldInstruction { }
public class WaitForEndOfFrame : YieldInstruction { }
public class WaitForFixedUpdate : YieldInstruction { }

public interface IEnumerator
{
    object Current { get; }
    bool MoveNext();
    void Reset();
}
```

#### 6.8 序列化系统（完全一致）

```csharp
[System.Serializable]
public class SerializableClass { }

public class MyComponent : MonoBehaviour
{
    [SerializeField] private int privateField;
    [SerializeField] protected float protectedField;
    public int publicField;  // 自动序列化
}
```

#### 6.9 其他核心类

```csharp
// Object基类
public class Object
{
    public string name { get; set; }
    public static void Destroy(Object obj, float t = 0.0f);
    public static void DestroyImmediate(Object obj);
    public static Object FindObjectOfType<T>() where T : Object;
    public static T[] FindObjectsOfType<T>() where T : Object;
    public static Object Instantiate(Object original);
    public static Object Instantiate(Object original, Vector3d position, Quaterniond rotation);
}

// Vector3d（双精度）
public struct Vector3d
{
    public double x, y, z;
    public static Vector3d zero { get; }
    public static Vector3d one { get; }
    public static Vector3d forward { get; }
    public static Vector3d up { get; }
    public static Vector3d right { get; }
    // ... 所有Unity Vector3的方法
}

// Quaterniond（双精度）
public struct Quaterniond
{
    public double x, y, z, w;
    public static Quaterniond identity { get; }
    // ... 所有Unity Quaternion的方法
}

// 物理组件
public class Rigidbody : Component { }
public class Collider : Component { }
public class BoxCollider : Collider { }
public class SphereCollider : Collider { }
public class MeshCollider : Collider { }
```

**关键文件**：

- `Scripts/Engine/EngineAPI.cs` - 引擎API绑定（P/Invoke）
- `Scripts/Components/MonoBehaviour.cs` - MonoBehaviour基类
- `Scripts/Runtime/GameObject.cs` - GameObject类
- `Scripts/Runtime/Transform.cs` - Transform类（双精度）
- `Scripts/Runtime/Component.cs` - Component基类
- `Scripts/Runtime/Time.cs` - Time类
- `Scripts/Runtime/Input.cs` - Input类
- `Scripts/Runtime/Coroutine.cs` - 协程系统
- `Scripts/Runtime/Serialization.cs` - 序列化系统
- `Scripts/Runtime/Math/Vector3d.cs` - 双精度向量
- `Scripts/Runtime/Math/Quaterniond.cs` - 双精度四元数
- `Scripts/Runtime/Math/Matrix4x4d.cs` - 双精度矩阵
- `Engine/Scripting/ScriptEngine.h` - C++脚本引擎（调用C#）
- `Engine/Scripting/ScriptBinding.h` - C++到C#绑定层

### 7. 物理系统

**设计**：

- 集成Bullet Physics（支持双精度）
- 物理组件（Rigidbody, Collider）
- 碰撞检测和响应
- 物理材质系统

**关键文件**：

- `Engine/Systems/Physics/PhysicsWorld.h` - 物理世界
- `Engine/Systems/Physics/Rigidbody.h` - 刚体组件
- `Engine/Systems/Physics/Collider.h` - 碰撞器组件

### 8. 资源管理系统

**设计**：

- 资源引用计数
- 异步加载
- 资源热更新支持
- 资源序列化（JSON/Binary）

**关键文件**：

- `Engine/Asset/AssetManager.h` - 资源管理器
- `Engine/Asset/Asset.h` - 资源基类
- `Engine/Asset/TextureAsset.h` - 纹理资源
- `Engine/Asset/MeshAsset.h` - 网格资源

### 9. 平台抽象层（多平台支持）

**设计要求**：参考Unity的平台抽象，支持多平台构建，优先实现PC平台。

**平台支持优先级**：

1. **PC平台（优先）**

   - Windows (x64)
   - Linux (x64)
   - macOS (x64/ARM64)

2. **未来扩展**

   - Android
   - iOS
   - WebGL

**平台抽象接口**：

```cpp
class IPlatform
{
public:
    // 窗口管理
    virtual WindowHandle CreateWindow(const WindowDesc& desc) = 0;
    virtual void DestroyWindow(WindowHandle handle) = 0;
    virtual void PollEvents() = 0;
    
    // 文件系统
    virtual std::string GetPersistentDataPath() = 0;
    virtual std::string GetStreamingAssetsPath() = 0;
    virtual bool FileExists(const std::string& path) = 0;
    virtual std::vector<uint8_t> ReadFile(const std::string& path) = 0;
    
    // 线程
    virtual ThreadHandle CreateThread(ThreadFunc func, void* data) = 0;
    virtual void JoinThread(ThreadHandle handle) = 0;
    
    // 时间
    virtual double GetTime() = 0;
    virtual uint64_t GetTicks() = 0;
    
    // 系统信息
    virtual std::string GetPlatformName() = 0;
    virtual std::string GetCPUName() = 0;
    virtual int GetCPUCoreCount() = 0;
    virtual size_t GetSystemMemoryMB() = 0;
};
```

**平台实现**：

- **Windows平台**
  - 窗口：Win32 API
  - 文件系统：Windows API
  - 线程：Windows Thread API
  - 时间：QueryPerformanceCounter

- **Linux平台**
  - 窗口：X11/Wayland + GLFW
  - 文件系统：POSIX API
  - 线程：pthread
  - 时间：clock_gettime

- **macOS平台**
  - 窗口：Cocoa + GLFW
  - 文件系统：Foundation API
  - 线程：pthread
  - 时间：mach_absolute_time

**关键文件**：

- `Engine/Platform/PlatformAPI.h` - 平台API接口
- `Engine/Platform/IPlatform.h` - 平台抽象基类
- `Engine/Platform/Windows/WindowsPlatform.h` - Windows实现
- `Engine/Platform/Linux/LinuxPlatform.h` - Linux实现
- `Engine/Platform/macOS/macOSPlatform.h` - macOS实现
- `Engine/Platform/PlatformManager.h` - 平台管理器（单例）

### 10. 构建系统（Unity风格Build Settings）

**设计要求**：完全仿照Unity的Build Settings界面和功能。

**Build Settings界面布局**：

```
┌─────────────────────────────────────────────────────┐
│ Build Settings                                      │
├─────────────────────────────────────────────────────┤
│                                                     │
│ Scenes In Build:                                    │
│ ┌───────────────────────────────────────────────┐ │
│ │ [0] Assets/Scenes/Main.unity                  │ │
│ │ [1] Assets/Scenes/Menu.unity                  │ │
│ │                                                 │ │
│ │ [+ Add Open Scenes]  [Remove]  [↑] [↓]        │ │
│ └───────────────────────────────────────────────┘ │
│                                                     │
│ Platform:                                          │
│ ┌───────────────────────────────────────────────┐ │
│ │ ○ PC, Mac & Linux Standalone                  │ │
│ │   ┌─────────────────────────────────────────┐ │ │
│ │   │ Target Platform: [Windows ▼]            │ │ │
│ │   │ Architecture:    [x86_64 ▼]             │ │ │
│ │   │ Scripting Backend: [Mono ▼]             │ │ │
│ │   └─────────────────────────────────────────┘ │ │
│ │                                                │ │
│ │ ○ Android                                      │ │
│ │ ○ iOS                                          │ │
│ │ ○ WebGL                                        │ │
│ └───────────────────────────────────────────────┘ │
│                                                     │
│ Build Options:                                     │
│ ☑ Development Build                               │
│ ☑ Script Debugging                                 │
│ ☐ Autoconnect Profiler                            │
│ ☐ Deep Profiling Support                          │
│ ☐ Scripts Only Build                              │
│                                                     │
│ Compression: [Default ▼]                           │
│                                                     │
│ [Build]  [Build And Run]  [Cancel]                │
└─────────────────────────────────────────────────────┘
```

**构建管道设计**：

```cpp
class BuildPipeline
{
public:
    // 构建配置
    struct BuildOptions
    {
        BuildTarget target;              // 目标平台
        BuildArchitecture architecture;   // 架构（x64, ARM64等）
        std::string outputPath;          // 输出路径
        std::vector<std::string> scenes; // 场景列表
        bool developmentBuild;           // 开发构建
        bool scriptDebugging;            // 脚本调试
        CompressionType compression;      // 压缩类型
    };
    
    // 执行构建
    bool Build(const BuildOptions& options);
    
private:
    // 构建步骤
    bool PrepareBuild(const BuildOptions& options);
    bool BuildScenes(const BuildOptions& options);
    bool BuildAssets(const BuildOptions& options);
    bool BuildScripts(const BuildOptions& options);
    bool PackageBuild(const BuildOptions& options);
    void CleanupBuild();
};
```

**构建流程**：

1. **准备阶段**

   - 验证场景文件
   - 检查平台支持
   - 创建输出目录
   - 清理旧构建

2. **场景构建**

   - 序列化场景数据
   - 优化场景结构
   - 生成场景索引

3. **资源构建**

   - 收集所有资源引用
   - 打包资源到AssetBundle
   - 压缩资源（可选）
   - 生成资源清单

4. **脚本构建**

   - 编译C#脚本（Mono/IL2CPP）
   - 生成脚本元数据
   - 链接脚本库

5. **打包阶段**

   - 复制可执行文件
   - 打包资源文件
   - 生成启动配置
   - 创建安装包（可选）

**PC平台构建细节**：

- **Windows构建**
  - 输出：`.exe` + 数据文件夹
  - 图标：`.ico`文件
  - 清单：嵌入应用清单
  - 依赖：打包DLL（或静态链接）

- **Linux构建**
  - 输出：可执行文件 + 数据文件夹
  - 权限：设置可执行权限
  - 依赖：打包`.so`库或静态链接
  - 打包：可选AppImage/DEB/RPM

- **macOS构建**
  - 输出：`.app` Bundle
  - Info.plist：应用信息配置
  - 签名：代码签名（可选）
  - 依赖：打包Framework或静态链接

**关键文件**：

- `Engine/Build/BuildPipeline.h` - 构建管道
- `Engine/Build/BuildOptions.h` - 构建选项
- `Engine/Build/PlatformBuilder.h` - 平台构建器基类
- `Engine/Build/Windows/WindowsBuilder.h` - Windows构建器
- `Engine/Build/Linux/LinuxBuilder.h` - Linux构建器
- `Engine/Build/macOS/macOSBuilder.h` - macOS构建器
- `Engine/Build/AssetBundler.h` - 资源打包器
- `Engine/UI/Editor/BuildSettings/BuildSettingsPanel.h` - Build Settings面板
- `Engine/UI/Editor/BuildSettings/SceneListWidget.h` - 场景列表组件
- `Engine/UI/Editor/BuildSettings/PlatformSelector.h` - 平台选择器

## 实现阶段

### 阶段1：核心基础设施和平台抽象层

1. 项目构建系统（CMake，支持多平台）
2. 平台抽象层实现（Windows/Linux/macOS）
3. 双精度数学库实现
4. ECS框架搭建
5. 基础内存管理

### 阶段2：场景和GameObject系统

1. Transform组件（双精度）
2. GameObject和Component基类
3. 场景管理系统
4. Hierarchy父子关系

### 阶段3：渲染系统

1. 渲染API抽象层
2. OpenGL后端实现
3. 基础渲染管线（Mesh, Shader, Texture）
4. 相机系统

### 阶段4：Unity Editor界面实现

1. ImGui渲染后端集成
2. 编辑器窗口系统（可停靠面板）
3. Scene View实现（3D场景编辑、Gizmo、相机控制）
4. Game View实现（运行时预览）
5. Hierarchy面板（场景树、右键菜单）
6. Inspector面板（属性编辑、组件管理）
7. Project面板（资源浏览器）
8. Console面板（日志系统）
9. 工具栏和菜单栏
10. 布局系统（保存/加载布局）

### 阶段5：物理系统

1. Bullet集成
2. 物理组件实现
3. 碰撞检测

### 阶段6：音频和输入系统

1. 音频系统（OpenAL/FMOD）
2. 输入系统（键盘、鼠标、手柄）

### 阶段7：C#脚本层（Unity API兼容）

1. C++/C#绑定层（P/Invoke或C++/CLI）
2. MonoBehaviour基类和生命周期系统
3. GameObject API实现（Find, Instantiate, Destroy等）
4. Transform API实现（双精度，所有Unity方法）
5. Component API实现（GetComponent, AddComponent等）
6. Time类实现
7. Input类实现（键盘、鼠标、手柄）
8. 协程系统（Coroutine, IEnumerator）
9. 序列化系统（SerializeField支持）
10. 物理事件系统（OnTriggerEnter, OnCollisionEnter等）
11. 反射系统（支持序列化和Inspector显示）

### 阶段8：资源管理

1. 资源加载系统
2. 序列化系统
3. 资源浏览器

### 阶段9：多平台构建系统（Unity风格）

1. 平台抽象层完善（Windows/Linux/macOS）
2. Build Settings面板实现（Unity风格界面）
3. 构建管道实现（场景构建、资源打包）
4. PC平台构建器实现

   - Windows构建器（.exe输出）
   - Linux构建器（可执行文件输出）
   - macOS构建器（.app Bundle输出）

5. AssetBundle系统（资源打包）
6. 构建选项系统（Development Build、Script Debugging等）
7. 构建日志和进度显示

## 技术选型

- **构建系统**: CMake（支持多平台交叉编译）
- **C++标准**: C++17
- **数学库**: 自定义双精度数学库（参考GLM）
- **物理引擎**: Bullet Physics 3（双精度模式）
- **音频库**: OpenAL Soft 或 FMOD
- **UI库**: Dear ImGui + ImGui扩展
  - **ImGui**: 核心UI库
  - **imgui_dock**: 可停靠窗口支持（Unity风格面板）
  - **ImGuizmo**: 3D Gizmo工具（Scene视图操作）
  - **ImGuiFileDialog**: 文件对话框
- **窗口库**: GLFW（跨平台窗口管理）
- **C#绑定**: C++/CLI 或 P/Invoke
- **C#运行时**: Mono 或 .NET（脚本编译和执行）
- **序列化**: JSON (nlohmann/json) + Binary
- **反射系统**: 自定义反射（C++） + C#原生反射
- **压缩库**: zlib 或 LZ4（资源压缩）

## 关键挑战和解决方案

1. **双精度到单精度转换**：渲染时使用相对坐标，避免精度丢失
2. **ECS与GameObject桥接**：ECS提供性能，GameObject提供易用性
3. **多后端渲染**：统一的抽象接口，各后端独立实现
4. **C#绑定性能**：减少跨语言调用，批量操作接口
5. **大场景优化**：空间分割、LOD、遮挡剔除
6. **跨平台构建**：CMake统一构建系统，平台特定代码隔离
7. **资源打包**：AssetBundle系统，支持平台特定资源变体
8. **平台差异处理**：文件路径、线程模型、窗口系统抽象

## 参考资源

- [UnityCsReference](https://github.com/Unity-Technologies/UnityCsReference) - Unity源码参考（**核心参考**）
- [Dear ImGui](https://github.com/ocornut/imgui) - UI库
- [ImGui Dock](https://github.com/leiradel/ImGuiDock) - 可停靠窗口扩展
- [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo) - 3D Gizmo工具
- [ImGuiFileDialog](https://github.com/aiekick/ImGuiFileDialog) - 文件对话框
- [Bullet Physics](https://github.com/bulletphysics/bullet3) - 物理引擎
- [bgfx](https://github.com/bkaradzic/bgfx) - 渲染抽象层参考（可选）

## Unity兼容性检查清单

### 界面兼容性

- [ ] Scene View布局和功能与Unity一致
- [ ] Game View布局和功能与Unity一致
- [ ] Hierarchy面板功能与Unity一致
- [ ] Inspector面板功能与Unity一致
- [ ] Project面板功能与Unity一致
- [ ] Console面板功能与Unity一致
- [ ] 工具栏按钮和功能与Unity一致
- [ ] 菜单栏结构与Unity一致
- [ ] 可停靠窗口系统（Dockable Windows）
- [ ] 布局保存和加载功能

### 脚本API兼容性

- [ ] MonoBehaviour生命周期方法完整实现
- [ ] GameObject API与Unity完全一致
- [ ] Transform API与Unity完全一致（双精度）
- [ ] Component API与Unity完全一致
- [ ] Time类与Unity完全一致
- [ ] Input类与Unity完全一致
- [ ] 协程系统与Unity完全一致
- [ ] 序列化系统与Unity兼容
- [ ] 物理事件系统完整实现
- [ ] 反射系统支持Inspector显示

### 多平台构建兼容性

- [ ] Build Settings界面与Unity一致
- [ ] PC平台构建支持（Windows/Linux/macOS）
- [ ] 场景列表管理功能
- [ ] 平台选择器功能
- [ ] 构建选项（Development Build、Script Debugging等）
- [ ] 资源打包系统（AssetBundle）
- [ ] 构建日志和进度显示
- [ ] 跨平台文件路径处理
- [ ] 平台特定资源变体支持
