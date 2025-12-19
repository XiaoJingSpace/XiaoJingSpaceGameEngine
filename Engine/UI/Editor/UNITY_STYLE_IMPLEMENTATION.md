# Unity 风格编辑器完整实现总结

参考 Unity C# 源代码 (https://github.com/Unity-Technologies/UnityCsReference) 实现的完整编辑器功能。

## 已实现的核心系统

### 1. EditorWindow 系统 ✅
- **基类**: `EditorWindow` - 所有编辑器窗口的基类
- **生命周期**: `OnEnable()`, `OnDisable()`, `OnFocus()`, `OnLostFocus()`, `OnDestroy()`
- **渲染**: `OnGUI()` 虚函数，类似 Unity 的 `OnGUI()`
- **窗口管理**: `EditorWindowManager` - 管理所有编辑器窗口
- **特性**: 支持窗口大小、位置、停靠、焦点管理

### 2. MenuItem 注册系统 ✅
- **MenuItemRegistry**: Unity 风格的菜单项注册系统
- **优先级支持**: 支持菜单项优先级排序
- **快捷键支持**: 菜单项可以绑定快捷键
- **动态菜单**: 支持运行时注册菜单项
- **宏支持**: `REGISTER_MENU_ITEM` 宏用于便捷注册

### 3. EditorUtility 工具类 ✅
参考 Unity 的 `EditorUtility` 类实现：
- `DisplayProgressBar()` - 显示进度条
- `DisplayDialog()` - 显示对话框
- `SetDirty()` / `IsDirty()` - 标记对象为脏
- `FocusProjectWindow()` - 聚焦项目窗口
- `PingObject()` - Ping 对象
- `SelectObject()` - 选择对象
- `CreatePrefab()` / `InstantiatePrefab()` - Prefab 操作
- `SaveScene()` / `OpenScene()` / `NewScene()` - 场景操作
- `ReimportAsset()` - 重新导入资源
- `LoadAssetAtPath()` - 加载资源
- `GUIDToAssetPath()` / `AssetPathToGUID()` - GUID 转换
- `FormatBytes()` / `FormatTime()` - 格式化工具

### 4. SerializedObject 系统 ✅
参考 Unity 的 `SerializedObject` / `SerializedProperty` 实现：
- **SerializedObject**: 序列化对象，用于编辑组件属性
- **SerializedProperty**: 序列化属性，支持各种数据类型
- **属性类型**: Integer, Float, Boolean, String, Vector2/3/4, Color, ObjectReference, Enum, Array
- **属性迭代**: `PropertyIterator` 用于遍历属性
- **修改应用**: `ApplyModifiedProperties()` 批量应用修改

### 5. Gizmos 绘制系统 ✅
参考 Unity 的 `Gizmos` 类实现：
- `DrawLine()` - 绘制线条
- `DrawRay()` - 绘制射线
- `DrawWireSphere()` / `DrawSphere()` - 绘制球体
- `DrawWireCube()` / `DrawCube()` - 绘制立方体
- `DrawWireMesh()` / `DrawMesh()` - 绘制网格
- `DrawIcon()` - 绘制图标
- `DrawFrustum()` - 绘制视锥体
- `SetColor()` / `GetColor()` - 设置/获取颜色
- `SetMatrix()` / `GetMatrix()` - 设置/获取矩阵

### 6. 完整的编辑器面板 ✅

#### Hierarchy Panel
- ✅ 树形结构显示
- ✅ 展开/折叠
- ✅ 搜索过滤
- ✅ 多选功能 (Ctrl+点击, Shift+点击)
- ✅ 拖拽排序和父子关系
- ✅ 右键菜单
- ✅ Prefab 实例显示

#### Inspector Panel
- ✅ GameObject 基本信息编辑
- ✅ Transform 组件编辑
- ✅ 组件列表显示
- ✅ 组件启用/禁用
- ✅ 组件复制/粘贴/重置
- ✅ 组件拖拽排序
- ✅ 属性编辑器 (数组、引用、枚举、颜色)
- ✅ 多选 Inspector 支持

#### Project Panel
- ✅ 文件夹树形结构
- ✅ 资源列表/网格视图
- ✅ 搜索和过滤
- ✅ 资源标签系统
- ✅ 高级搜索 (类型过滤、正则表达式)
- ✅ 资源导入设置 (纹理、网格、音频)
- ✅ 资源预览
- ✅ 文件操作 (创建、删除、重命名)

#### Console Panel
- ✅ 日志显示 (Info, Warning, Error)
- ✅ 日志过滤和搜索
- ✅ 堆栈跟踪显示和展开
- ✅ 日志导出 (TXT, CSV, HTML)
- ✅ 日志统计
- ✅ 时间过滤

#### Scene View Panel
- ✅ 3D 场景视图
- ✅ ImGuizmo 集成 (Translate/Rotate/Scale)
- ✅ 相机控制 (Orbit, Pan, Zoom, F 键聚焦)
- ✅ 对象选择 (点击、多选、框选)
- ✅ Gizmo 操作
- ✅ 视图模式切换
- ✅ 网格显示

#### Game View Panel
- ✅ 运行时预览
- ✅ 分辨率选择 (包括自定义分辨率)
- ✅ 性能统计 (FPS, Draw Calls, Triangles, Memory)
- ✅ 渲染到纹理集成
- ✅ 宽高比锁定

### 7. 编辑器系统功能 ✅

#### 布局管理
- ✅ 布局保存/加载
- ✅ 预设布局 (Default, 2 by 3, 4 Split, Tall, Wide)
- ✅ 布局导入/导出

#### 快捷键系统
- ✅ 快捷键注册和管理
- ✅ 快捷键自定义
- ✅ 冲突检测
- ✅ 快捷键导入/导出
- ✅ 快捷键搜索

#### 主题系统
- ✅ Light/Dark/Custom 主题
- ✅ 颜色自定义
- ✅ 主题导入/导出
- ✅ 主题预设

#### Undo/Redo 系统
- ✅ 命令模式实现
- ✅ Transform 操作撤销
- ✅ GameObject 操作撤销
- ✅ 组件操作撤销

## Unity API 兼容性

### 编辑器 API 映射

| Unity API | 引擎实现 | 状态 |
|-----------|---------|------|
| `EditorWindow` | `EditorWindow` | ✅ |
| `EditorUtility` | `EditorUtility` | ✅ |
| `SerializedObject` | `SerializedObject` | ✅ |
| `SerializedProperty` | `SerializedProperty` | ✅ |
| `Gizmos` | `Gizmos` | ✅ |
| `MenuItem` attribute | `MenuItemRegistry` | ✅ |
| `EditorGUI` | `PropertyEditor` | ✅ |
| `Selection` | `SelectionManager` | ✅ |
| `AssetDatabase` | `AssetDatabase` | ✅ |
| `PrefabUtility` | `PrefabManager` | ✅ |

## 使用示例

### 创建自定义编辑器窗口

```cpp
#include "Engine/UI/Editor/EditorWindow.h"

class MyCustomWindow : public Engine::UI::EditorWindow {
public:
    void OnGUI() override {
        ImGui::Text("Hello from custom window!");
        if (ImGui::Button("Click Me")) {
            Engine::Core::Log::Info("Button clicked!");
        }
    }
    
    void OnEnable() override {
        Engine::Core::Log::Info("Window opened");
    }
    
    void OnDisable() override {
        Engine::Core::Log::Info("Window closed");
    }
};

// 注册窗口
auto& windowManager = Engine::UI::EditorWindowManager::GetInstance();
windowManager.RegisterWindow<MyCustomWindow>("Window/My Custom Window", "My Custom Window");
```

### 注册菜单项

```cpp
#include "Engine/UI/Editor/MenuItemRegistry.h"

// 使用 MenuItemRegistry
MenuItemRegistry::RegisterMenuItem("Tools/My Tool",
    []() {
        Engine::Core::Log::Info("My Tool executed!");
    },
    MenuItemRegistry::Priority::Normal,
    "Ctrl+T");

// 或使用宏
void MyToolFunction() {
    Engine::Core::Log::Info("My Tool executed!");
}

REGISTER_MENU_ITEM("Tools/My Tool", MyToolFunction, 
                   MenuItemRegistry::Priority::Normal, "Ctrl+T");
```

### 使用 EditorUtility

```cpp
#include "Engine/UI/Editor/EditorUtility.h"

// 显示进度条
EditorUtility::DisplayProgressBar("Importing", "Importing assets...", 0.5f);

// 显示对话框
int result = EditorUtility::DisplayDialog("Confirm", "Are you sure?", "Yes", "No");

// 选择对象
EditorUtility::SelectObject(entityId);

// Ping 对象
EditorUtility::PingObject(entityId);
```

### 使用 SerializedObject

```cpp
#include "Engine/UI/Editor/SerializedObject.h"

// 创建序列化对象
auto* component = gameObject->GetComponent<MyComponent>();
SerializedObject serializedObj(component);

// 获取属性
SerializedProperty prop = serializedObj.GetProperty("myProperty");

// 编辑属性
if (prop.GetPropertyType() == SerializedProperty::PropertyType::Float) {
    float value = prop.GetFloatValue();
    value += 1.0f;
    prop.SetFloatValue(value);
}

// 应用修改
serializedObj.ApplyModifiedProperties();
```

### 使用 Gizmos

```cpp
#include "Engine/UI/Editor/Gizmos.h"

// 设置颜色
Gizmos::SetColor(Math::Color(1.0f, 0.0f, 0.0f, 1.0f)); // Red

// 绘制线条
Gizmos::DrawLine(Math::Vector3d(0, 0, 0), Math::Vector3d(10, 10, 10));

// 绘制球体
Gizmos::DrawWireSphere(Math::Vector3d(5, 5, 5), 2.0f);

// 绘制立方体
Gizmos::DrawWireCube(Math::Vector3d(0, 0, 0), Math::Vector3d(2, 2, 2));
```

## 文件结构

```
Engine/UI/Editor/
├── EditorWindow.h/cpp          # 编辑器窗口基类
├── EditorWindowManager.h/cpp   # 窗口管理器
├── EditorUtility.h/cpp         # 编辑器工具类
├── SerializedObject.h/cpp      # 序列化对象系统
├── MenuItemRegistry.h/cpp      # 菜单项注册系统
├── Gizmos.h/cpp                # Gizmos 绘制系统
├── PropertyEditor.h/cpp        # 属性编辑器
├── HierarchyPanel.h/cpp        # 层级面板
├── InspectorPanel.h/cpp        # 检视面板
├── ProjectPanel.h/cpp          # 项目面板
├── ConsolePanel.h/cpp          # 控制台面板
├── SceneViewPanel.h/cpp        # 场景视图面板
├── GameViewPanel.h/cpp         # 游戏视图面板
├── Toolbar.h/cpp               # 工具栏
├── MenuBar.h/cpp               # 菜单栏
├── SelectionManager.h/cpp      # 选择管理
├── UndoSystem.h/cpp            # 撤销系统
├── ShortcutManager.h/cpp       # 快捷键管理
├── LayoutManager.h/cpp         # 布局管理
├── ThemeManager.h/cpp          # 主题管理
└── EditorUI.h/cpp              # 编辑器 UI 管理器
```

## 与 Unity 的对比

### 相似之处
- ✅ EditorWindow 基类系统
- ✅ OnGUI() 渲染模式
- ✅ MenuItem 注册系统
- ✅ EditorUtility 工具函数
- ✅ SerializedObject/Property 系统
- ✅ Gizmos 绘制系统
- ✅ 面板布局和停靠
- ✅ 撤销/重做系统

### 差异
- 🔄 使用 C++ 而非 C#
- 🔄 使用 ImGui 而非 Unity 的 GUI 系统
- 🔄 使用 EntityID 而非 GameObject 引用
- 🔄 反射系统需要手动实现（C++ 限制）

## 下一步改进

1. **反射系统增强**: 完善 C++ 反射系统以支持自动属性发现
2. **PropertyDrawer 系统**: 实现自定义属性绘制器
3. **Handles 系统**: 实现 Unity 风格的 Handles 交互工具
4. **AssetDatabase 增强**: 完善资源数据库功能
5. **EditorPrefs**: 实现编辑器偏好设置系统
6. **ScriptableObject 支持**: 实现 ScriptableObject 系统

## 参考

- Unity C# Reference Source: https://github.com/Unity-Technologies/UnityCsReference
- Unity Editor API Documentation: https://docs.unity3d.com/ScriptReference/Editor.html
