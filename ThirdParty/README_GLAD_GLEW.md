# GLAD/GLEW 配置说明

## 概述

本项目支持使用 GLAD 或 GLEW 作为 OpenGL 扩展加载器。优先使用 GLAD，如果 GLAD 不可用则回退到 GLEW，如果两者都不可用则使用系统 OpenGL 头文件（功能受限）。

## 配置方法

### 方法1：使用 GLAD（推荐）

1. 访问 [GLAD 在线生成器](https://glad.sh)
2. 选择以下配置：
   - **Language**: C/C++
   - **Specification**: OpenGL
   - **gl Version**: 3.3
   - **Profile**: Core
   - **Generate a loader**: Yes
3. 点击 "Generate" 下载 ZIP 文件
4. 解压文件到 `ThirdParty/glad_generated/` 目录
5. 确保目录结构如下：
   ```
   ThirdParty/glad_generated/
     include/
       glad/
         gl.h
       KHR/
         khrplatform.h
     src/
       glad.c
   ```

### 方法2：使用 GLEW

1. 下载 GLEW 源代码：
   ```bash
   git clone https://github.com/nigels-com/glew.git ThirdParty/glew
   ```
2. 确保以下文件存在：
   - `ThirdParty/glew/src/glew.c` 或 `ThirdParty/glew/auto/src/glew.c`
   - `ThirdParty/glew/include/GL/glew.h` 或 `ThirdParty/glew/auto/include/GL/glew.h`

### 方法3：使用系统 OpenGL 头文件（不推荐）

如果没有 GLAD 或 GLEW，项目会使用系统 OpenGL 头文件，但功能受限（仅支持 OpenGL 1.1 的基本功能）。

## CMake 配置

CMake 会自动检测 GLAD 或 GLEW：

- 如果找到 GLAD，会使用 GLAD
- 否则如果找到 GLEW，会使用 GLEW
- 如果两者都未找到，会使用系统 OpenGL 头文件（带扩展定义）

## 使用说明

在代码中，OpenGL 函数和常量会自动可用：

```cpp
#include "Engine/Renderer/OpenGL/OpenGLUtils.h"

// OpenGL 函数和常量会自动可用（通过 GLAD/GLEW 或扩展定义）
glTexImage3D(...);
glGenerateMipmap(...);
```

## 故障排除

### GLAD/GLEW 未找到

如果 CMake 配置时显示警告：
```
No OpenGL loader found (GLAD or GLEW)
```

请按照上述方法1或方法2配置 GLAD 或 GLEW。

### 编译错误：未定义的 OpenGL 常量

如果遇到未定义的 OpenGL 常量错误，请确保：
1. GLAD 或 GLEW 已正确配置
2. `OpenGLExtensions.h` 文件包含在编译中（自动包含）

### 运行时错误：OpenGL 函数未加载

如果使用 GLAD，需要在创建 OpenGL 上下文后调用：
```cpp
gladLoadGL();
```

如果使用 GLEW，需要调用：
```cpp
glewInit();
```

这些调用通常在 `OpenGLRenderAPI::Initialize()` 中自动完成。
