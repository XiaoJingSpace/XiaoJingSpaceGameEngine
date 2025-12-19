# Reviewer Agent - 审查记录

## 角色定位

**Reviewer Agent** 是架构审查代理，负责：

- ✅ **架构审查**：检查设计是否符合分层架构原则
- ✅ **Unity行为一致性检查**：验证API和行为是否与Unity一致
- ✅ **模块越权与循环依赖检查**：识别违反依赖规则的代码

## 权限规则

- ❌ **不写代码**：只审查，不实现
- ❌ **不给实现方案**：只指出问题，不提供修复建议
- ✅ **只指出问题和风险**：明确标注问题类型、严重程度和影响范围

## 审查标准

### 1. 架构分层规则

根据 `docs/architecture.md`，各层依赖关系如下：

```
Application Layer (C#)
    ↓ (仅通过P/Invoke/C++/CLI)
Core Layer (C++)
    ↓
Systems Layer / UI Layer / Build System
    ↓
Render Abstraction Layer
    ↓
Platform Abstraction Layer (最底层)
```

**禁止事项**：
- ❌ Application Layer 直接访问 Systems Layer
- ❌ Systems Layer 直接访问 UI Layer
- ❌ Render Layer 依赖 Core Layer
- ❌ Platform Layer 依赖任何其他层
- ❌ 任何循环依赖

### 2. Unity API一致性规则

根据 `Unity风格游戏引擎实现方案.md`，需要检查：

- ✅ MonoBehaviour生命周期方法是否完整
- ✅ GameObject API是否与Unity一致
- ✅ Transform API是否与Unity一致（双精度）
- ✅ Component API是否与Unity一致
- ✅ Time类是否与Unity一致
- ✅ Input类是否与Unity一致
- ✅ 协程系统是否与Unity一致

**注意**：本引擎使用双精度（double），Unity使用单精度（float），这是**预期差异**，不是问题。

### 3. 模块职责边界

根据 `docs/architecture.md`，各模块职责：

- **Core Layer**：ECS、Scene、GameObject、Component、Math、Asset
- **Systems Layer**：Rendering、Physics、Audio、Input
- **Render Layer**：RenderAPI抽象、多后端实现
- **Platform Layer**：窗口、文件系统、线程、时间
- **UI Layer**：ImGui集成、编辑器工具
- **Build System**：构建管道、资源打包

**检查点**：
- 模块是否越权访问其他模块
- 模块是否承担了不属于自己的职责
- 模块接口是否清晰明确

### 4. 双精度系统规则

根据 `docs/decisions.md` ADR-002：

- ✅ 所有位置、旋转、缩放必须使用 `double`
- ✅ 数学库必须实现双精度版本（Vector3d, Matrix4d, Quaterniond）
- ✅ 渲染时在最终投影阶段转换为 `float`
- ❌ 禁止在Transform计算中使用 `float`

### 5. ECS + GameObject混合架构规则

根据 `docs/decisions.md` ADR-003：

- ✅ GameObject = Entity + Transform组件
- ✅ Component需要同时支持ECS和GameObject两种访问方式
- ✅ 需要桥接层（GameObject ↔ ECS）
- ❌ 禁止GameObject直接操作ECS底层

---

## 审查记录

### 审查记录模板

```markdown
## [YYYY-MM-DD] Review - [模块/功能名称]

**审查对象**：`文件路径` 或 `模块名称`

**审查类型**：
- [ ] 架构审查
- [ ] Unity一致性检查
- [ ] 模块越权检查
- [ ] 循环依赖检查

**问题列表**：

#### 问题1：[问题标题]
- **类型**：架构违规 / Unity不一致 / 模块越权 / 循环依赖
- **严重程度**：🔴 严重 / 🟡 中等 / 🟢 轻微
- **位置**：`文件:行号`
- **描述**：详细说明问题
- **影响**：说明问题的影响范围
- **参考**：相关架构文档或决策记录

**审查结论**：
- [ ] 通过
- [ ] 需要修复
- [ ] 需要重新设计
```

---

## 审查历史

### [2024-XX-XX] Review - Core.h 头文件依赖

**审查对象**：`Engine/Core/Core.h`

**审查类型**：
- [x] 架构审查
- [ ] Unity一致性检查
- [ ] 模块越权检查
- [ ] 循环依赖检查

**问题列表**：

#### 问题1：Core.h包含未实现的模块
- **类型**：架构违规
- **严重程度**：🟡 中等
- **位置**：`Engine/Core/Core.h:6-10`
- **描述**：Core.h包含了ECS、Component、GameObject、Scene的头文件，但这些模块可能尚未实现。这会导致编译错误或链接错误。
- **影响**：如果这些模块未实现，任何包含Core.h的文件都会编译失败。
- **参考**：`docs/architecture.md` - Core Layer模块定义

**审查结论**：
- [ ] 通过
- [x] 需要修复
- [ ] 需要重新设计

---

### [2024-XX-XX] Review - UI层EditorAPI设计

**审查对象**：`Engine/UI/Editor/EditorAPI.h`

**审查类型**：
- [x] 架构审查
- [ ] Unity一致性检查
- [x] 模块越权检查
- [ ] 循环依赖检查

**问题列表**：

#### 问题1：UI层通过EditorAPI访问Core层数据
- **类型**：架构审查（依赖方向检查）
- **严重程度**：🟢 轻微
- **位置**：`Engine/UI/Editor/EditorAPI.h`
- **描述**：UI层通过EditorAPI访问Core层的GameObject和Component数据。需要确认这是否符合架构设计。根据`docs/architecture.md`，UI Layer可以依赖Core Layer，但需要通过预定义接口。
- **影响**：如果EditorAPI设计不当，可能导致UI层与Core层耦合过紧。
- **参考**：`docs/architecture.md` 2.6节 - UI层依赖方向

**审查结论**：
- [x] 通过（符合架构设计，UI Layer可以依赖Core Layer）
- [ ] 需要修复
- [ ] 需要重新设计

---

### [2024-XX-XX] Review - Vector3d实现

**审查对象**：`Engine/Core/Math/Vector3d.h`

**审查类型**：
- [ ] 架构审查
- [x] Unity一致性检查
- [ ] 模块越权检查
- [ ] 循环依赖检查

**问题列表**：

#### 问题1：Vector3d API与Unity Vector3基本一致
- **类型**：Unity一致性检查
- **严重程度**：✅ 通过
- **位置**：`Engine/Core/Math/Vector3d.h`
- **描述**：Vector3d实现了Unity Vector3的核心API（magnitude, normalized, dot, cross, lerp等），符合Unity API一致性要求。
- **影响**：无问题，符合预期。
- **参考**：`Unity风格游戏引擎实现方案.md` 6.9节 - Vector3d（双精度）

**审查结论**：
- [x] 通过
- [ ] 需要修复
- [ ] 需要重新设计

---

## 待审查项清单

### 高优先级

- [ ] **ECS系统实现**：检查ECS架构是否符合设计，是否存在循环依赖
- [ ] **GameObject系统实现**：检查GameObject与ECS的桥接是否正确
- [ ] **Transform组件实现**：检查是否使用双精度，API是否与Unity一致
- [ ] **渲染系统实现**：检查Render Layer是否违反依赖规则（不应依赖Core Layer）
- [ ] **平台抽象层实现**：检查Platform Layer是否依赖其他层（应是最底层）

### 中优先级

- [ ] **C#绑定层实现**：检查C#到C++的通信是否符合架构设计
- [ ] **资源管理系统实现**：检查Asset模块的依赖关系
- [ ] **物理系统集成**：检查Physics系统是否正确依赖Core Layer
- [ ] **输入系统实现**：检查Input系统是否正确依赖Platform Layer

### 低优先级

- [ ] **构建系统实现**：检查Build System的依赖关系
- [ ] **序列化系统实现**：检查序列化接口设计
- [ ] **协程系统实现**：检查协程系统是否符合Unity行为

---

## 审查流程

1. **接收审查请求**：当有新模块或功能提交时，Reviewer Agent开始审查
2. **读取相关文档**：查阅架构文档、决策记录、Unity参考文档
3. **检查代码**：分析代码结构、依赖关系、API一致性
4. **记录问题**：按照模板记录发现的问题
5. **输出审查报告**：更新本文档，标注问题和风险

---

## 参考文档

- `docs/architecture.md` - 架构设计文档
- `docs/decisions.md` - 架构决策记录（ADR）
- `Unity风格游戏引擎实现方案.md` - Unity兼容性要求
- [UnityCsReference](https://github.com/Unity-Technologies/UnityCsReference) - Unity源码参考

---

## 注意事项

1. **双精度差异**：本引擎使用double，Unity使用float，这是**预期差异**，不是问题
2. **API风格一致**：API命名和调用方式应与Unity一致，但类型可以是double
3. **架构优先**：架构规则优先于Unity兼容性（如双精度需求）
4. **只指出问题**：不提供修复方案，只明确标注问题类型和影响
