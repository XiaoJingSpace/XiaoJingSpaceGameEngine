# Editor UI - Hierarchy + Inspector 最小闭环

## 概述

实现了 Unity Editor 风格的 Hierarchy 和 Inspector 面板的最小闭环功能。UI 层通过 `EditorAPI` 访问引擎数据，不直接操作 Core 数据结构。

## 架构设计

### EditorAPI
- **职责**: 提供 UI 层访问引擎数据的唯一接口
- **原则**: 只通过公开的 Engine API 操作数据，不修改 Core 数据结构
- **位置**: `Engine/UI/Editor/EditorAPI.h` 和 `EditorAPI.cpp`

### HierarchyPanel
- **功能**: 显示场景中的 GameObject 树形结构
- **特性**:
  - 树形展开/折叠
  - 搜索过滤
  - 右键菜单（创建、复制、删除、激活/停用）
  - 选择 GameObject

### InspectorPanel
- **功能**: 显示和编辑选中 GameObject 的属性
- **特性**:
  - GameObject 基本信息（名称、激活状态）
  - Transform 组件编辑（Position、Rotation、Scale）
  - Component 列表显示
  - Add Component 按钮（基础实现）

### SelectionManager
- **功能**: 管理当前选中的 GameObject
- **实现**: 单例模式，协调 Hierarchy 和 Inspector 之间的选择状态

## 使用方法

### 1. 初始化 EditorUI

```cpp
#include "Engine/UI/UI.h"

// 创建 EditorUI 实例
Engine::UI::EditorUI editorUI;

// 初始化
editorUI.Initialize();

// 设置当前场景（必须在渲染前调用）
Engine::Scene* currentScene = ...; // 获取当前场景
editorUI.SetCurrentScene(currentScene);
```

### 2. 在渲染循环中调用

```cpp
// 在 ImGui 的渲染循环中
void RenderEditor() {
    // 设置 ImGui docking（如果需要）
    // ImGui::DockSpaceOverViewport(...);
    
    // 渲染编辑器 UI
    editorUI.Render();
}
```

### 3. 基本工作流程

1. **选择 GameObject**: 在 Hierarchy 面板中点击 GameObject
2. **查看属性**: Inspector 面板自动显示选中 GameObject 的属性
3. **编辑属性**: 在 Inspector 中修改 Transform 的 Position、Rotation、Scale
4. **创建 GameObject**: 点击 Hierarchy 中的 "+ Create" 按钮
5. **删除 GameObject**: 右键点击 GameObject，选择 "Delete"

## API 说明

### EditorAPI::SetCurrentScene()
设置当前活动场景。必须在调用 `Render()` 之前设置。

### EditorAPI::GetRootGameObjects()
获取场景中所有根 GameObject（没有父对象的 GameObject）。

### EditorAPI::GetGameObjectInfo(EntityID)
根据 EntityID 获取 GameObject 的信息。

### EditorAPI::SetSelectedGameObject(EntityID)
设置当前选中的 GameObject。

### EditorAPI::GetTransformInfo(EntityID)
获取 GameObject 的 Transform 数据。

### EditorAPI::SetTransformPosition/Rotation/Scale()
设置 Transform 的位置、旋转、缩放。

## 当前限制

1. **Component 管理**: 
   - Add Component 功能已实现接口，但需要组件类型注册系统才能完整工作
   - Remove Component 功能需要类型信息才能实现

2. **Component 属性显示**:
   - 目前只显示 Component 类型名称和启用状态
   - 需要反射系统才能显示 Component 的具体属性

3. **场景管理**:
   - 目前只支持单个活动场景
   - 多场景支持需要 SceneManager

## 扩展方向

1. **组件类型注册系统**: 实现组件工厂和类型注册，支持动态添加组件
2. **反射系统**: 实现属性反射，支持在 Inspector 中显示和编辑任意组件属性
3. **场景管理**: 实现 SceneManager，支持多场景切换
4. **拖拽支持**: 在 Hierarchy 中支持拖拽改变父子关系
5. **撤销/重做**: 实现操作历史记录，支持撤销和重做

## 注意事项

- UI 层**不能**直接访问 Core 数据结构
- 所有数据操作必须通过 `EditorAPI`
- `EditorAPI` 的实现必须只使用公开的 Engine API
- EntityID 是 `uint64_t` 类型，对应 ECS Entity ID
