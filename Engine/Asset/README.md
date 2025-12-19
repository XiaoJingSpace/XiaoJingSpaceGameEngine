# Asset System

Unity风格的资源管理系统，支持纹理、Shader、材质、动画和Timeline资源。

## 已实现的系统

### 1. Asset基类系统
- `Asset.h/cpp` - 资源基类，提供GUID、路径、名称管理
- `AssetManager.h/cpp` - 资源管理器，提供加载、缓存、查找功能

### 2. 纹理系统
- `TextureAsset.h/cpp` - Unity风格的纹理资源
- `TextureImporter.h/cpp` - 纹理导入器（支持PNG、JPEG、DDS、KTX等格式）
- `TextureManager.h/cpp` - 纹理管理器（缓存、引用计数）
- `TextureTypes.h` - 纹理类型定义（FilterMode、WrapMode等）

### 3. Shader系统
- `ShaderAsset.h/cpp` - Unity风格的Shader资源（支持ShaderLab语法）
- `ShaderLabParser.h/cpp` - ShaderLab语法解析器
- `ShaderCompiler.h/cpp` - Shader编译器（支持GLSL、HLSL、SPIR-V）

### 4. 材质系统
- `Material.h/cpp` - Unity风格的材质资源
  - 支持Shader属性管理
  - 支持Shader Keywords
  - 支持材质实例化
  - 支持渲染状态设置

### 5. 动画系统
- `AnimationClip.h/cpp` - 动画片段资源
  - 支持位置、旋转、缩放动画曲线
  - 支持自定义属性动画曲线

### 6. Timeline系统
- `TimelineAsset.h/cpp` - Timeline资源
  - 支持多轨道（Track）管理
  - 支持动画轨道

## 使用示例

### 加载纹理
```cpp
auto& textureManager = Asset::TextureManager::GetInstance();
auto texture = textureManager.LoadTexture("Assets/Textures/MyTexture.png");
```

### 创建材质
```cpp
auto material = std::make_shared<Asset::Material>(shaderAsset);
material->SetColor("_Color", Asset::Color(1.0f, 0.0f, 0.0f, 1.0f));
material->SetTexture("_MainTex", textureAsset);
```

### 使用Animator
```cpp
auto animator = gameObject->AddComponent<Systems::Animation::Animator>();
animator->AddState("Idle", idleClip);
animator->Play("Idle");
```

## 注意事项

- 纹理导入器需要集成stb_image和gli库才能完整支持所有格式
- Shader编译器需要集成shaderc或glslang库才能编译Shader
- 所有系统均支持双精度坐标系，兼容大空间游戏场景
