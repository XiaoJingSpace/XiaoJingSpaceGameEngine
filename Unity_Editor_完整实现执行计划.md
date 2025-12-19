# Unity Editor 完整实现执行计划

## 执行策略

按照优先级和依赖关系，分阶段实现所有缺失和不完整的功能。

## 阶段1：完善不完整功能（快速修复）

### 1.1 完善 PropertyDrawer 系统
**文件**: `Engine/UI/Editor/PropertyDrawer.cpp`

**任务**: 完整实现 MinMaxSliderPropertyDrawer
- 添加 SerializedProperty 的 Vector2 支持（GetVector2Value/SetVector2Value）
- 实现 MinMaxSlider UI（使用 ImGui::DragFloatRange2 或自定义滑块）
- 支持 min 和 max 限制

**依赖**: 需要先添加 SerializedProperty::Vector2 支持

### 1.2 完善 Handles 系统
**文件**: `Engine/UI/Editor/Handles.cpp`

**任务**: 
- 完整实现 RotationHandle（使用 DrawWireArc 绘制旋转环，处理鼠标拖拽）
- 完整实现 ScaleHandle（绘制缩放手柄，处理鼠标拖拽）
- 完善 FreeMoveHandle（实现鼠标拖拽交互）
- 实现 RectHandle（用于 RectTransform）

**依赖**: 需要 SceneViewPanel 的鼠标输入支持

### 1.3 完善 SerializedObject 系统
**文件**: `Engine/UI/Editor/SerializedObject.h/cpp`

**任务**:
- 添加 Vector2 支持（GetVector2Value/SetVector2Value）
- 完善嵌套对象支持（递归收集子属性）
- 完善多对象编辑支持（合并多个对象的属性值）

## 阶段2：核心编辑器窗口（P0）

### 2.1 Animation Window（动画窗口）
**新建文件**: 
- `Engine/UI/Editor/Windows/AnimationWindow.h/cpp`
- `Engine/UI/Editor/AnimationCurveEditor.h/cpp`

**功能**:
- 动画曲线编辑器UI（时间轴、值轴、曲线绘制）
- 关键帧编辑（添加、删除、移动、选择）
- 切线编辑（自动、线性、贝塞尔、手动）
- 动画预览（播放、暂停、停止、时间控制）
- 曲线类型选择（线性、常量、缓入、缓出、缓入缓出）

**依赖**: AnimationClip 数据结构已存在

### 2.2 Animator Window（动画控制器窗口）
**新建文件**:
- `Engine/UI/Editor/Windows/AnimatorWindow.h/cpp`
- `Engine/UI/Editor/StateMachineEditor.h/cpp`

**功能**:
- 状态机可视化编辑器（节点图）
- 状态创建和编辑（右键菜单、属性面板）
- 过渡创建和编辑（拖拽连线、条件编辑）
- 参数管理UI（Float、Bool、Trigger、Int）
- 动画层管理UI
- 动画混合树编辑器（可选）

**依赖**: Animator 组件已存在

### 2.3 Timeline Window（时间轴窗口）
**新建文件**:
- `Engine/UI/Editor/Windows/TimelineWindow.h/cpp`
- `Engine/UI/Editor/TimelineEditor.h/cpp`

**功能**:
- 时间轴UI（时间标尺、播放头、缩放）
- 轨道编辑（添加、删除、重命名轨道）
- 剪辑编辑（创建、删除、移动、调整大小、分割）
- 播放控制（播放、暂停、停止、循环）
- 绑定对象管理（拖拽绑定 GameObject）

**依赖**: TimelineAsset 和 PlayableDirector 已存在

### 2.4 Prefab Mode（预制体模式）
**新建文件**:
- `Engine/UI/Editor/Windows/PrefabModeWindow.h/cpp`

**功能**:
- Prefab隔离编辑模式（临时场景、独立层级视图）
- Prefab场景视图（显示Prefab内容）
- Prefab层级视图（显示Prefab结构）
- Prefab覆盖显示（高亮显示覆盖的属性）
- Prefab应用和还原按钮

**依赖**: Prefab 系统已存在

### 2.5 Profiler Window（性能分析器窗口）
**新建文件**:
- `Engine/UI/Editor/Windows/ProfilerWindow.h/cpp`
- `Engine/UI/Editor/ProfilerDataCollector.h/cpp`

**功能**:
- CPU性能分析（函数调用栈、时间统计）
- GPU性能分析（渲染命令、GPU时间）
- 内存分析（分配、释放、泄漏检测）
- 渲染分析（Draw Calls、Batches、SetPass Calls）
- 音频分析（音频源、音频剪辑）
- 物理分析（物理更新、碰撞检测）
- 性能数据记录和回放
- 性能数据导出

**依赖**: GameViewPanel 已有基础性能统计

## 阶段3：重要功能（P1）

### 3.1 Shader Editor（着色器编辑器）
**新建文件**:
- `Engine/UI/Editor/Windows/ShaderEditorWindow.h/cpp`
- `Engine/UI/Editor/ShaderGraphEditor.h/cpp`

**功能**:
- 着色器代码编辑器（使用 ImGui::InputTextMultiline 或集成代码编辑器库）
- 语法高亮（关键字、字符串、注释）
- 着色器预览（实时渲染预览）
- 属性编辑（Shader 属性面板）
- Shader Graph可视化编辑器（节点图编辑器）

**依赖**: ShaderAsset 和 ShaderLab 解析器已存在

### 3.2 Lighting Window（光照窗口）
**新建文件**:
- `Engine/UI/Editor/Windows/LightingWindow.h/cpp`

**功能**:
- 场景光照设置（环境光、天空盒）
- 全局光照设置（GI 模式、光照贴图分辨率）
- 光照贴图设置（烘焙设置、光照探针组）
- 光照探针设置（创建、编辑、删除探针）
- 光照预览（实时预览）

**依赖**: Light 组件已存在

### 3.3 Audio Mixer Window（音频混合器窗口）
**新建文件**:
- `Engine/UI/Editor/Windows/AudioMixerWindow.h/cpp`

**功能**:
- 音频混合器系统（AudioMixer 类）
- 音频组管理（主组、子组、发送组）
- 音频效果器编辑（EQ、压缩、混响等）
- 音频发送和接收（组间发送）
- 音频快照管理（保存、加载快照）

**依赖**: AudioClip 和 AudioSource 已存在

### 3.4 Material Inspector 完善
**文件**: `Engine/UI/Editor/InspectorPanel.cpp`

**功能**:
- 完整材质属性编辑（所有 Shader 属性）
- 实时材质预览（使用 RenderTexture 渲染预览）
- 材质变体管理（创建、删除变体）
- 材质预设（保存、加载预设）

### 3.5 Asset Preview 完善
**文件**: `Engine/UI/Editor/AssetPreview.cpp`

**功能**:
- 实时材质预览（使用 RenderTexture）
- 实时 Shader 预览（使用 RenderTexture）
- Prefab预览（显示 Prefab 层级和预览）
- 场景预览（显示场景缩略图）

## 阶段4：功能增强（P2）

### 4.1 Package Manager UI
**新建文件**:
- `Engine/UI/Editor/Windows/PackageManagerWindow.h/cpp`

**功能**:
- 包列表显示
- 包安装和卸载UI
- 包更新UI
- 包搜索

### 4.2 Asset Bundles 管理
**新建文件**:
- `Engine/UI/Editor/Windows/AssetBundleWindow.h/cpp`

**功能**:
- Asset Bundle 创建
- Asset Bundle 管理UI

### 4.3 版本控制集成
**新建文件**:
- `Engine/UI/Editor/VersionControl.h/cpp`

**功能**:
- Git 集成
- SVN 集成

### 4.4 场景视图增强
**文件**: `Engine/UI/Editor/SceneViewPanel.cpp`

**功能**:
- Fly 模式（WASD 飞行控制）
- 场景视图叠加层（Overlays）
- 场景视图快捷菜单

### 4.5 Inspector 增强
**文件**: `Engine/UI/Editor/InspectorPanel.cpp`

**功能**:
- 锁定 Inspector（锁定当前选择）
- Inspector 调试模式（显示内部属性）
- 嵌套对象完整支持

## 实现顺序建议

### 第一批（快速修复，1-2天）
1. 完善 PropertyDrawer（MinMaxSlider）
2. 完善 Handles（RotationHandle、ScaleHandle、RectHandle）
3. 完善 SerializedObject（Vector2、嵌套对象）

### 第二批（核心窗口，5-7天）
4. Animation Window
5. Animator Window
6. Timeline Window
7. Prefab Mode
8. Profiler Window

### 第三批（重要功能，3-5天）
9. Shader Editor
10. Lighting Window
11. Audio Mixer Window
12. Material Inspector 完善
13. Asset Preview 完善

### 第四批（功能增强，2-3天）
14. Package Manager UI
15. Asset Bundles 管理
16. 版本控制集成
17. 场景视图增强
18. Inspector 增强

## 技术要点

### Animation Window
- 使用 ImGui 绘制曲线（ImDrawList）
- 关键帧选择和多选
- 贝塞尔曲线插值
- 时间轴缩放和平移

### Animator Window
- 使用 ImGui 节点图（ImGui::GetWindowDrawList 绘制节点和连线）
- 状态机数据序列化
- 过渡条件编辑

### Timeline Window
- 时间轴UI（使用 ImGui 绘制）
- 轨道和剪辑的拖拽交互
- 播放头同步

### Profiler Window
- 性能数据收集（Hook 到各个系统）
- 数据可视化（使用 ImGui 绘制图表）
- 数据记录和回放

### Shader Editor
- 代码编辑器（考虑集成 ImGuiColorTextEdit 或类似库）
- 语法高亮（关键字匹配）
- Shader 预览（使用 RenderTexture）

## 文件修改清单

### 需要修改的现有文件
1. `Engine/UI/Editor/PropertyDrawer.cpp` - 完善 MinMaxSliderPropertyDrawer
2. `Engine/UI/Editor/Handles.cpp` - 完善 RotationHandle、ScaleHandle、FreeMoveHandle，实现 RectHandle
3. `Engine/UI/Editor/SerializedObject.h/cpp` - 添加 Vector2 支持，完善嵌套对象
4. `Engine/UI/Editor/AssetPreview.cpp` - 完善材质和 Shader 预览
5. `Engine/UI/Editor/InspectorPanel.cpp` - 完善材质检视器
6. `Engine/UI/Editor/SceneViewPanel.cpp` - 添加 Fly 模式和叠加层
7. `Engine/UI/CMakeLists.txt` - 添加新文件到编译列表

### 需要新建的文件（18个）
1. `Engine/UI/Editor/Windows/AnimationWindow.h/cpp`
2. `Engine/UI/Editor/Windows/AnimatorWindow.h/cpp`
3. `Engine/UI/Editor/Windows/TimelineWindow.h/cpp`
4. `Engine/UI/Editor/Windows/PrefabModeWindow.h/cpp`
5. `Engine/UI/Editor/Windows/ProfilerWindow.h/cpp`
6. `Engine/UI/Editor/Windows/ShaderEditorWindow.h/cpp`
7. `Engine/UI/Editor/Windows/LightingWindow.h/cpp`
8. `Engine/UI/Editor/Windows/AudioMixerWindow.h/cpp`
9. `Engine/UI/Editor/Windows/PackageManagerWindow.h/cpp`
10. `Engine/UI/Editor/Windows/AssetBundleWindow.h/cpp`
11. `Engine/UI/Editor/AnimationCurveEditor.h/cpp`
12. `Engine/UI/Editor/StateMachineEditor.h/cpp`
13. `Engine/UI/Editor/TimelineEditor.h/cpp`
14. `Engine/UI/Editor/ShaderGraphEditor.h/cpp`
15. `Engine/UI/Editor/ProfilerDataCollector.h/cpp`
16. `Engine/UI/Editor/VersionControl.h/cpp`
17. `Engine/Systems/Audio/AudioMixer.h/cpp`（如果需要）
18. `Engine/Systems/Rendering/LightProbe.h/cpp`（如果需要）

## 预计工作量

- **阶段1（完善）**: 1-2天
- **阶段2（P0核心窗口）**: 5-7天
- **阶段3（P1重要功能）**: 3-5天
- **阶段4（P2增强）**: 2-3天

**总计**: 11-17天

## 开始执行

建议从阶段1开始，快速修复不完整的功能，然后按顺序实现各个窗口。
