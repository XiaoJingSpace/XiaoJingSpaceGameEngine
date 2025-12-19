# UGUI System - Unity风格UI系统

## 概述

实现了类似Unity UGUI的运行时UI系统，支持Canvas、RectTransform、事件系统等核心功能。

## 已实现的组件

### 核心组件

1. **Canvas** (`Canvas.h/cpp`)
   - Screen Space Overlay模式
   - Screen Space Camera模式
   - World Space模式
   - 缩放模式（恒定像素大小、随屏幕大小缩放、恒定物理大小）
   - 参考分辨率设置
   - 排序顺序（Sorting Order）

2. **RectTransform** (`RectTransform.h/cpp`)
   - 锚点系统（Anchor Min/Max）
   - 轴心点（Pivot）
   - 锚定位置（Anchored Position）
   - 尺寸增量（Size Delta）
   - 旋转（Z轴）
   - 缩放
   - 锚点预设（TopLeft, TopCenter, TopRight等）
   - 父子关系支持

3. **EventSystem** (`EventSystem.h/cpp`)
   - 鼠标事件处理（点击、拖拽、滚轮）
   - UI射线检测
   - 事件分发系统
   - 选中对象管理
   - 事件处理器注册

4. **GraphicRaycaster** (`GraphicRaycaster.h/cpp`)
   - UI元素射线检测
   - 阻塞设置
   - 反转图形忽略

5. **CanvasRenderer** (`CanvasRenderer.h/cpp`)
   - UI渲染器基类
   - 颜色和透明度设置
   - 裁剪支持
   - 材质支持
   - 自定义三角形渲染

### UI组件

1. **Image** (`Image.h/cpp`)
   - 简单图片显示
   - 九宫格切片（Sliced）
   - 平铺（Tiled）
   - 填充（Filled）- 支持进度条等
   - 颜色着色
   - 保持宽高比

2. **Text** (`Text.h/cpp`)
   - 文本显示
   - 字体大小设置
   - 文本对齐（9种对齐方式）
   - 文本溢出处理
   - 自适应大小（Best Fit）
   - 富文本支持（Rich Text）

3. **Button** (`Button.h/cpp`)
   - 按钮点击事件
   - 交互状态（Normal, Highlighted, Pressed, Disabled）
   - 颜色状态设置
   - OnClick回调
   - 事件处理集成

## 使用示例

### 创建Canvas

```cpp
// 创建Canvas GameObject
GameObject* canvasObj = scene->CreateGameObject("Canvas");
Canvas* canvas = canvasObj->AddComponent<Canvas>();

// 设置为Screen Space Overlay
canvas->SetRenderMode(Canvas::RenderMode::ScreenSpaceOverlay);

// 设置参考分辨率
canvas->SetReferenceResolution(1920.0, 1080.0);
canvas->SetMatchWidthOrHeight(0.5); // 匹配宽度和高度
```

### 创建UI元素

```cpp
// 创建Image
GameObject* imageObj = scene->CreateGameObject("Image");
imageObj->SetParent(canvasObj);

RectTransform* rectTransform = imageObj->AddComponent<RectTransform>();
rectTransform->SetAnchorPreset(RectTransform::AnchorPreset::MiddleCenter);
rectTransform->SetSizeDelta(Math::Vector2d(200.0, 100.0));
rectTransform->SetAnchoredPosition(Math::Vector2d::zero);

Image* image = imageObj->AddComponent<Image>();
image->SetColor(Math::Color::white());
```

### 创建Button

```cpp
// 创建Button
GameObject* buttonObj = scene->CreateGameObject("Button");
buttonObj->SetParent(canvasObj);

RectTransform* buttonRect = buttonObj->AddComponent<RectTransform>();
buttonRect->SetAnchorPreset(RectTransform::AnchorPreset::MiddleCenter);
buttonRect->SetSizeDelta(Math::Vector2d(150.0, 50.0));

// 添加Image作为背景
Image* buttonImage = buttonObj->AddComponent<Image>();
buttonImage->SetColor(Math::Color(0.2f, 0.6f, 1.0f, 1.0f));

// 添加Button组件
Button* button = buttonObj->AddComponent<Button>();
button->SetOnClick([]() {
    std::cout << "Button clicked!" << std::endl;
});
```

### 创建Text

```cpp
// 创建Text
GameObject* textObj = scene->CreateGameObject("Text");
textObj->SetParent(canvasObj);

RectTransform* textRect = textObj->AddComponent<RectTransform>();
textRect->SetAnchorPreset(RectTransform::AnchorPreset::MiddleCenter);
textRect->SetSizeDelta(Math::Vector2d(200.0, 50.0));

Text* text = textObj->AddComponent<Text>();
text->SetText("Hello, UGUI!");
text->SetFontSize(24);
text->SetAlignment(Text::Alignment::MiddleCenter);
text->SetColor(Math::Color::white());
```

## 初始化EventSystem

```cpp
// 在应用启动时初始化EventSystem
EventSystem::GetInstance().Initialize();

// 在更新循环中更新EventSystem
EventSystem::GetInstance().Update(deltaTime);
```

## 待实现功能

以下功能已规划但尚未完全实现：

1. **InputField** - 输入框组件
2. **Slider** - 滑动条组件
3. **Toggle** - 开关组件
4. **ScrollView** - 滚动视图组件
5. **Panel** - 面板容器组件
6. **Layout组件** - HorizontalLayoutGroup, VerticalLayoutGroup等
7. **Mask** - UI遮罩
8. **Raycast实际实现** - 完整的UI射线检测算法
9. **UI渲染集成** - 与渲染系统的完整集成
10. **字体系统** - Font资源加载和文本渲染

## 架构设计

UGUI系统采用组件化设计，与Unity的UGUI系统类似：

- **Canvas**: 管理UI渲染层级和缩放
- **RectTransform**: UI专用的Transform，使用Rect而不是3D坐标
- **EventSystem**: 统一的事件处理系统
- **CanvasRenderer**: UI渲染基类，所有UI图形组件继承自它
- **UI组件**: Image、Text、Button等，继承自CanvasRenderer

## 文件结构

```
Engine/Systems/UI/
├── Canvas.h/cpp              # Canvas组件
├── RectTransform.h/cpp       # RectTransform组件
├── EventSystem.h/cpp        # 事件系统
├── GraphicRaycaster.h/cpp   # 射线检测器
├── CanvasRenderer.h/cpp     # UI渲染器基类
├── Image.h/cpp              # Image组件
├── Text.h/cpp               # Text组件
├── Button.h/cpp              # Button组件
└── CMakeLists.txt           # 构建配置
```

## 注意事项

1. **渲染集成**: UI渲染需要与渲染系统集成，目前CanvasRenderer的Render方法需要实现实际的渲染逻辑。

2. **射线检测**: GraphicRaycaster的Raycast方法需要实现完整的UI元素遍历和碰撞检测。

3. **字体系统**: Text组件需要字体资源系统支持，目前使用占位符。

4. **纹理系统**: Image组件需要Texture2D资源支持。

5. **事件系统**: EventSystem需要与输入系统（Input）集成，目前已有基础集成。

## 未来改进

1. 完整的UI渲染管线集成
2. 字体和纹理资源系统
3. UI动画系统
4. UI布局组件（Layout Groups）
5. UI遮罩和裁剪
6. UI批处理优化
7. UI Canvas分层和排序优化
