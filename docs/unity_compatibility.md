# Unity兼容性策略

本文档定义引擎与Unity的兼容性策略，明确哪些部分必须100%兼容，哪些部分允许差异。

## 1. 兼容性原则

### 1.1 核心原则

- **API风格100%兼容**：C#脚本API与Unity完全一致
- **编辑器界面100%兼容**：编辑器布局、功能和交互与Unity一致
- **构建系统100%兼容**：Build Settings界面和功能与Unity一致
- **数据类型允许差异**：双精度类型（double）是核心需求，与Unity的float不同

### 1.2 兼容性等级

- **Level 1 - 必须100%兼容**：核心API、编辑器界面、构建系统
- **Level 2 - 高度兼容**：组件系统、生命周期、事件系统
- **Level 3 - 允许差异**：数据类型（double vs float）、底层实现细节

## 2. API兼容性策略

### 2.1 必须100%兼容的API

#### MonoBehaviour生命周期

**要求**：与Unity完全一致

```csharp
// ✅ 必须实现的方法（按Unity顺序）
protected virtual void Awake() { }
protected virtual void OnEnable() { }
protected virtual void Start() { }
protected virtual void FixedUpdate() { }
protected virtual void Update() { }
protected virtual void LateUpdate() { }
protected virtual void OnGUI() { }
protected virtual void OnDisable() { }
protected virtual void OnDestroy() { }

// ✅ 物理事件（必须实现）
protected virtual void OnTriggerEnter(Collider other) { }
protected virtual void OnTriggerExit(Collider other) { }
protected virtual void OnTriggerStay(Collider other) { }
protected virtual void OnCollisionEnter(Collision collision) { }
protected virtual void OnCollisionExit(Collision collision) { }
protected virtual void OnCollisionStay(Collision collision) { }

// ✅ 协程（必须实现）
public Coroutine StartCoroutine(IEnumerator routine);
public void StopCoroutine(Coroutine routine);
public void StopAllCoroutines();
```

**兼容性检查**：
- [ ] 方法签名完全一致
- [ ] 调用时机完全一致
- [ ] 执行顺序完全一致

#### GameObject API

**要求**：与Unity完全一致

```csharp
// ✅ 属性（必须实现）
public Transform transform { get; }
public string name { get; set; }
public bool activeSelf { get; }
public bool activeInHierarchy { get; }
public int layer { get; set; }
public string tag { get; set; }

// ✅ 静态方法（必须实现）
public static GameObject CreatePrimitive(PrimitiveType type);
public static void Destroy(Object obj, float t = 0.0f);
public static void DestroyImmediate(Object obj);
public static void DontDestroyOnLoad(Object target);
public static GameObject Find(string name);
public static GameObject FindGameObjectWithTag(string tag);
public static GameObject[] FindGameObjectsWithTag(string tag);

// ✅ 组件操作（必须实现）
public T GetComponent<T>() where T : Component;
public T[] GetComponents<T>() where T : Component;
public T GetComponentInChildren<T>() where T : Component;
public T[] GetComponentsInChildren<T>() where T : Component;
public T GetComponentInParent<T>() where T : Component;
public T AddComponent<T>() where T : Component;
public void SetActive(bool value);
```

**兼容性检查**：
- [ ] 方法签名完全一致
- [ ] 行为完全一致
- [ ] 性能特征相似

#### Component API

**要求**：与Unity完全一致

```csharp
// ✅ 属性（必须实现）
public GameObject gameObject { get; }
public Transform transform { get; }
public string tag { get; set; }

// ✅ 方法（必须实现）
public T GetComponent<T>() where T : Component;
public T[] GetComponents<T>() where T : Component;
public T GetComponentInChildren<T>() where T : Component;
public T GetComponentInParent<T>() where T : Component;
```

**兼容性检查**：
- [ ] 方法签名完全一致
- [ ] 行为完全一致

#### Time类

**要求**：与Unity完全一致

```csharp
public class Time
{
    public static float time { get; }
    public static float timeSinceLevelLoad { get; }
    public static float deltaTime { get; }
    public static float fixedTime { get; }
    public static float fixedDeltaTime { get; set; }
    public static float unscaledTime { get; }
    public static float unscaledDeltaTime { get; }
    public static float timeScale { get; set; }
    public static int frameCount { get; }
    public static float realtimeSinceStartup { get; }
    public static int captureFramerate { get; set; }
}
```

**兼容性检查**：
- [ ] 属性签名完全一致
- [ ] 行为完全一致

#### Input类

**要求**：与Unity完全一致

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
    
    // 触摸输入
    public static bool touchSupported { get; }
    public static int touchCount { get; }
    public static Touch GetTouch(int index);
    public static Touch[] touches { get; }
}
```

**兼容性检查**：
- [ ] 方法签名完全一致
- [ ] 行为完全一致
- [ ] KeyCode枚举值一致

### 2.2 允许差异的API

#### Transform API（双精度差异）

**要求**：API风格一致，但使用双精度类型

```csharp
// ⚠️ 差异：使用Vector3d而非Vector3（双精度）
public Vector3d position { get; set; }        // Unity: Vector3
public Vector3d localPosition { get; set; }   // Unity: Vector3
public Quaterniond rotation { get; set; }     // Unity: Quaternion
public Vector3d localScale { get; set; }      // Unity: Vector3

// ✅ 方法签名一致
public void Translate(Vector3d translation, Space relativeTo = Space.Self);
public void Rotate(Vector3d eulerAngles, Space relativeTo = Space.Self);
public void LookAt(Transform target, Vector3d worldUp);
```

**差异说明**：
- API风格与Unity完全一致
- 数据类型使用双精度（double）而非单精度（float）
- 这是核心需求，不能妥协

**兼容性检查**：
- [ ] API风格一致
- [ ] 方法签名一致（类型不同）
- [ ] 行为一致（精度更高）

#### 数学类型（双精度差异）

**要求**：提供双精度版本，命名添加"d"后缀

```csharp
// ⚠️ 差异：双精度类型
public struct Vector3d { }      // Unity: Vector3 (float)
public struct Quaterniond { }   // Unity: Quaternion (float)
public struct Matrix4x4d { }   // Unity: Matrix4x4 (float)

// ✅ 可选：提供float版本（兼容性）
public struct Vector3 { }       // 单精度版本（可选）
```

**差异说明**：
- 默认使用双精度类型（Vector3d）
- 可选提供单精度版本（Vector3）用于兼容
- 文档明确说明差异

**兼容性检查**：
- [ ] 提供双精度版本
- [ ] 可选提供单精度版本
- [ ] 文档说明差异

## 3. 编辑器界面兼容性策略

### 3.1 必须100%兼容的界面

#### Scene View（场景视图）

**要求**：布局、功能和交互与Unity完全一致

- [ ] 3D场景渲染和编辑
- [ ] Gizmo工具（移动/旋转/缩放）
- [ ] 相机控制（Orbit/Pan/Zoom）
- [ ] 网格和辅助线显示
- [ ] 对象选择和操作
- [ ] 工具栏按钮位置和功能一致

#### Game View（游戏视图）

**要求**：布局和功能与Unity完全一致

- [ ] 游戏运行时预览
- [ ] 分辨率选择下拉菜单
- [ ] 缩放控制
- [ ] 全屏切换
- [ ] 工具栏位置一致

#### Hierarchy（层级面板）

**要求**：功能和交互与Unity完全一致

- [ ] 场景对象树形结构
- [ ] 父子关系显示
- [ ] 右键菜单（Create, Delete, Duplicate等）
- [ ] 拖拽排序
- [ ] 搜索过滤
- [ ] 展开/折叠功能

#### Inspector（检视面板）

**要求**：功能和交互与Unity完全一致

- [ ] 选中对象属性显示
- [ ] Transform编辑（Position/Rotation/Scale）
- [ ] 组件列表和属性编辑
- [ ] Add Component按钮
- [ ] Remove Component功能
- [ ] 序列化字段编辑
- [ ] 属性折叠/展开

#### Project（项目面板）

**要求**：功能和交互与Unity完全一致

- [ ] 资源浏览器（文件夹树）
- [ ] 资源预览
- [ ] 资源搜索
- [ ] 右键菜单（Create, Import, Delete等）
- [ ] 资源拖拽到场景

#### Console（控制台）

**要求**：功能和交互与Unity完全一致

- [ ] 日志输出（Info/Warning/Error）
- [ ] 日志过滤（Clear/Collapse）
- [ ] 错误堆栈显示
- [ ] Clear on Play选项
- [ ] 日志颜色和图标

#### 工具栏

**要求**：按钮位置和功能与Unity完全一致

- [ ] Play/Pause/Stop按钮
- [ ] Step按钮（逐帧调试）
- [ ] Layer下拉菜单
- [ ] Layout下拉菜单（保存/加载布局）
- [ ] 按钮位置和图标一致

#### 菜单栏

**要求**：菜单结构和功能与Unity完全一致

- [ ] File菜单（New Scene, Open Scene, Save Scene等）
- [ ] Edit菜单（Undo, Redo, Preferences等）
- [ ] GameObject菜单（Create Empty, Create Primitive等）
- [ ] Component菜单（Add Component等）
- [ ] Window菜单（Scene, Game, Inspector等）
- [ ] Help菜单（Documentation, About等）

### 3.2 允许差异的界面

#### UI风格

**要求**：功能一致，但UI风格可以略有差异

- ⚠️ 使用ImGui渲染，风格可能与Unity不完全一致
- ✅ 功能必须完全一致
- ✅ 布局必须完全一致
- ⚠️ 颜色和字体可以不同（但需专业）

**差异说明**：
- ImGui是即时模式UI，风格与Unity的保留模式UI不同
- 优先保证功能和布局一致
- 风格差异可接受

## 4. 构建系统兼容性策略

### 4.1 必须100%兼容的功能

#### Build Settings界面

**要求**：界面布局和功能与Unity完全一致

- [ ] Scenes In Build列表
- [ ] 平台选择器（PC, Android, iOS等）
- [ ] 平台选项（Target Platform, Architecture等）
- [ ] 构建选项（Development Build, Script Debugging等）
- [ ] Compression选项
- [ ] Build和Build And Run按钮

#### 构建功能

**要求**：构建行为和输出与Unity一致

- [ ] 场景序列化
- [ ] 资源打包（AssetBundle）
- [ ] 脚本编译
- [ ] 平台特定构建
- [ ] 构建日志和进度显示

### 4.2 允许差异的功能

#### 平台支持

**要求**：优先支持PC平台，移动平台后续扩展

- ✅ Windows构建（必须）
- ✅ Linux构建（必须）
- ✅ macOS构建（必须）
- ⚠️ Android构建（后续）
- ⚠️ iOS构建（后续）
- ⚠️ WebGL构建（后续）

**差异说明**：
- PC平台必须完全支持
- 移动平台分阶段实现
- 文档明确说明支持范围

## 5. 兼容性检查清单

### 5.1 API兼容性检查

- [ ] MonoBehaviour生命周期方法完整实现
- [ ] GameObject API与Unity完全一致
- [ ] Transform API风格一致（类型差异已说明）
- [ ] Component API与Unity完全一致
- [ ] Time类与Unity完全一致
- [ ] Input类与Unity完全一致
- [ ] 协程系统与Unity完全一致
- [ ] 序列化系统与Unity兼容
- [ ] 物理事件系统完整实现

### 5.2 编辑器界面兼容性检查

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

### 5.3 构建系统兼容性检查

- [ ] Build Settings界面与Unity一致
- [ ] PC平台构建支持（Windows/Linux/macOS）
- [ ] 场景列表管理功能
- [ ] 平台选择器功能
- [ ] 构建选项（Development Build、Script Debugging等）
- [ ] 资源打包系统（AssetBundle）
- [ ] 构建日志和进度显示
- [ ] 跨平台文件路径处理

## 6. 迁移指南

### 6.1 Unity项目迁移

**步骤**：
1. 导出Unity场景数据（JSON格式）
2. 转换资源格式（纹理、模型等）
3. 修改脚本中的Vector3为Vector3d（如需要）
4. 重新编译脚本
5. 导入到本引擎

**注意事项**：
- Vector3需要改为Vector3d（如果使用双精度）
- 某些Unity特性可能不支持（需检查）
- 资源格式可能需要转换

### 6.2 兼容性文档

**要求**：
- 提供Unity API对照表
- 提供迁移指南
- 提供差异说明文档
- 提供示例代码

## 7. 兼容性测试

### 7.1 API测试

- 单元测试：每个API方法都有测试用例
- 集成测试：Unity示例项目迁移测试
- 性能测试：API性能与Unity对比

### 7.2 界面测试

- 功能测试：每个面板功能测试
- 交互测试：用户交互测试
- 布局测试：布局一致性测试

### 7.3 构建测试

- 构建测试：每个平台构建测试
- 输出测试：构建输出验证
- 运行测试：构建产物运行测试

## 8. 兼容性维护

### 8.1 版本跟踪

- 跟踪Unity版本更新
- 跟踪API变更
- 更新兼容性文档

### 8.2 反馈机制

- 收集用户反馈
- 修复兼容性问题
- 更新兼容性策略

