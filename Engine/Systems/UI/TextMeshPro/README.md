# TextMeshPro System

## 概述

实现了类似Unity TextMeshPro的高级文本渲染系统，提供高质量文本渲染、富文本支持和文本效果。

## 已实现的组件

### 核心组件

1. **FontAsset** (`FontAsset.h/cpp`)
   - 字体资源管理
   - 字符信息存储（UV坐标、尺寸、基线等）
   - 字距调整（Kerning）
   - 动态字符图集
   - 多图集支持
   - 字体度量（行高、基线等）

2. **Material** (`Material.h/cpp`)
   - 文本渲染材质
   - 文本效果支持：
     - 阴影（Shadow）
     - 轮廓（Outline）
     - 发光（Glow）
     - 下划线（Underline）
     - 删除线（Strikethrough）
   - 混合模式设置
   - 深度测试/写入控制

3. **RichTextParser** (`RichTextParser.h/cpp`)
   - 富文本标签解析
   - 支持的标签：
     - `<color=#RRGGBB>` - 颜色
     - `<size=12>` - 字体大小
     - `<b>`, `<i>`, `<u>`, `<s>` - 粗体、斜体、下划线、删除线
     - `<alpha=0.5>` - 透明度
     - `<rotate=45>` - 旋转
     - `<scale=1.5>` - 缩放
     - `<offset=x,y>` - 偏移
     - `<link=id>` - 链接
     - `<sprite=name>` - 精灵
     - `<align=left|center|right>` - 对齐
     - 更多标签支持
   - 标签提取和移除
   - 字符样式应用

4. **TextMeshPro** (`TextMeshPro.h/cpp`)
   - 高级文本渲染组件
   - 文本对齐（9种对齐方式）
   - 文本溢出处理（溢出、省略号、遮罩、截断、分页）
   - 文本包装模式（不换行、正常换行、不打断单词）
   - 间距控制（行间距、字符间距、单词间距、段落间距）
   - 富文本支持
   - 自动大小调整
   - 文本边界计算

## 使用示例

### 创建Font Asset

```cpp
// 创建字体资源
FontAsset* fontAsset = new FontAsset();
fontAsset->CreateFromSystemFont("Arial", 16, 1024, 1024);

// 或从文件加载
fontAsset->LoadFromFile("Assets/Fonts/Arial.asset");
```

### 创建TextMeshPro组件

```cpp
// 创建TextMeshPro GameObject
GameObject* textObj = scene->CreateGameObject("TextMeshPro");
textObj->SetParent(canvasObj);

RectTransform* rectTransform = textObj->AddComponent<RectTransform>();
rectTransform->SetAnchorPreset(RectTransform::AnchorPreset::MiddleCenter);
rectTransform->SetSizeDelta(Math::Vector2d(400.0, 200.0));

// 创建TextMeshPro组件
TextMeshPro* tmp = textObj->AddComponent<TextMeshPro>();
tmp->SetFontAsset(fontAsset);
tmp->SetText("Hello, TextMeshPro!");
tmp->SetFontSize(24);
tmp->SetAlignment(TextMeshPro::Alignment::MiddleCenter);
tmp->SetColor(Math::Color::white());
```

### 使用富文本

```cpp
// 设置富文本
tmp->SetText("<color=#FF0000>Red</color> <color=#00FF00>Green</color> <color=#0000FF>Blue</color>");
tmp->SetText("<size=20>Large</size> <size=12>Normal</size> <size=8>Small</size>");
tmp->SetText("<b>Bold</b> <i>Italic</i> <u>Underline</u> <s>Strikethrough</s>");
tmp->SetText("<color=#FF0000><size=24><b>Bold Red Large Text</b></size></color>");
```

### 使用文本效果

```cpp
// 创建材质
Material* material = new Material();

// 启用阴影
material->SetShadowEnabled(true);
material->SetShadowColor(Math::Color::black());
material->SetShadowOffset(Math::Vector2d(2.0, -2.0));
material->SetShadowSoftness(0.5);

// 启用轮廓
material->SetOutlineEnabled(true);
material->SetOutlineColor(Math::Color::black());
material->SetOutlineWidth(0.2);

// 启用发光
material->SetGlowEnabled(true);
material->SetGlowColor(Math::Color::yellow());
material->SetGlowPower(2.0);

// 应用到TextMeshPro
tmp->SetMaterial(material);
```

### 文本布局控制

```cpp
// 设置对齐方式
tmp->SetAlignment(TextMeshPro::Alignment::TopLeft);

// 设置溢出模式
tmp->SetOverflowMode(TextMeshPro::OverflowMode::Ellipsis);

// 设置文本包装
tmp->SetTextWrappingMode(TextMeshPro::TextWrappingMode::Normal);

// 设置间距
tmp->SetLineSpacing(1.2);           // 行间距
tmp->SetCharacterSpacing(0.5);      // 字符间距
tmp->SetWordSpacing(2.0);            // 单词间距
tmp->SetParagraphSpacing(10.0);     // 段落间距
```

## 富文本标签参考

### 颜色
- `<color=#FF0000>` - 红色文本
- `<color=#00FF00>` - 绿色文本
- `<color=#0000FF>` - 蓝色文本
- `<color=white>` - 命名颜色
- `</color>` - 结束颜色标签

### 大小
- `<size=20>` - 设置字体大小为20
- `</size>` - 结束大小标签

### 样式
- `<b>...</b>` - 粗体
- `<i>...</i>` - 斜体
- `<u>...</u>` - 下划线
- `<s>...</s>` - 删除线

### 效果
- `<alpha=0.5>` - 设置透明度为0.5
- `<rotate=45>` - 旋转45度
- `<scale=1.5>` - 缩放1.5倍
- `<offset=5,10>` - 偏移(5, 10)

### 对齐
- `<align=left>` - 左对齐
- `<align=center>` - 居中
- `<align=right>` - 右对齐

## 架构设计

TextMeshPro系统采用模块化设计：

1. **FontAsset**: 管理字体资源和字符信息
2. **Material**: 控制文本渲染效果
3. **RichTextParser**: 解析富文本标签
4. **TextMeshPro**: 主组件，整合所有功能

## 文件结构

```
Engine/Systems/UI/TextMeshPro/
├── FontAsset.h/cpp          # 字体资源
├── Material.h/cpp            # 文本材质
├── RichTextParser.h/cpp      # 富文本解析器
├── TextMeshPro.h/cpp         # TextMeshPro组件
└── README.md                 # 本文档
```

## 待实现功能

以下功能已规划但尚未完全实现：

1. **SDF渲染** - Signed Distance Field渲染算法
2. **字符动画** - 字符级别的动画系统
3. **字体图集生成** - 从系统字体生成图集
4. **字体文件加载** - 从TTF/OTF文件加载字体
5. **文本布局算法** - 完整的文本布局和换行算法
6. **文本效果渲染** - 阴影、轮廓、发光等效果的实际渲染
7. **链接点击** - 富文本链接的交互
8. **精灵支持** - 文本中嵌入精灵图片
9. **文本选择** - 文本选择和复制功能
10. **性能优化** - 文本批处理和缓存优化

## 注意事项

1. **字体资源**: FontAsset需要实际的字体加载和纹理图集生成实现。

2. **渲染集成**: TextMeshPro的渲染需要与渲染系统集成，实现SDF渲染。

3. **文本布局**: LayoutText方法需要实现完整的文本布局算法，包括换行、对齐等。

4. **文本效果**: Material中的效果需要在渲染管线中实现。

5. **性能**: 大量文本渲染时需要考虑批处理和缓存优化。

## 与Unity TextMeshPro的对比

| 功能 | Unity TMP | 本实现 | 状态 |
|------|-----------|--------|------|
| 基础文本渲染 | ✅ | ✅ | 框架完成 |
| 富文本支持 | ✅ | ✅ | 解析完成 |
| 文本效果 | ✅ | ✅ | 接口完成 |
| SDF渲染 | ✅ | ❌ | 待实现 |
| 字符动画 | ✅ | ❌ | 待实现 |
| 字体图集 | ✅ | ⚠️ | 部分实现 |
| 文本布局 | ✅ | ⚠️ | 部分实现 |

## 未来改进

1. 完整的SDF渲染管线
2. 字符动画系统
3. 字体资源系统完善
4. 文本布局算法优化
5. 性能优化和批处理
6. 更多富文本标签支持
7. 文本交互功能（选择、复制等）
