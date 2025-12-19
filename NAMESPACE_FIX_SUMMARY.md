# 命名空间冲突修复总结

## 问题描述

编译时出现 `Engine::std` 命名空间冲突错误，导致标准库类型（如 `std::locale`、`std::_Locinfo`）无法正确解析。

## 根本原因

在 `Engine` 命名空间内使用 `std::` 时，如果存在命名空间污染或命名空间嵌套问题，编译器可能会将 `std` 解析为 `Engine::std`，导致标准库类型无法找到。

## 修复方案

将所有在 `Engine` 命名空间内使用的 `std::` 改为 `::std::`，明确指定使用全局命名空间的 `std`。

## 已修复的文件

### Math 库文件
- ✅ `Engine/Core/Math/Quaterniond.h` - 所有 `std::` 改为 `::std::`
- ✅ `Engine/Core/Math/Vector3d.h` - 所有 `std::` 改为 `::std::`
- ✅ `Engine/Core/Math/Vector2d.h` - 所有 `std::` 改为 `::std::`
- ✅ `Engine/Core/Math/Matrix4d.h` - 所有 `std::` 改为 `::std::`
- ✅ `Engine/Core/Math/Plane.h` - 所有 `std::` 改为 `::std::`
- ✅ `Engine/Core/Math/Bounds.h` - 所有 `std::` 改为 `::std::`
- ✅ `Engine/Core/Math/Ray.h` - 所有 `std::` 改为 `::std::`

### Core 库文件
- ✅ `Engine/Core/Log.h` - 所有 `std::string` 改为 `::std::string`
- ✅ `Engine/Core/Log.cpp` - 所有 `std::string` 改为 `::std::string`

### Utils 库文件
- ✅ `Engine/Core/Utils/GUID.h` - 已使用 `::std::`
- ✅ `Engine/Core/Utils/GUID.cpp` - 已使用 `::std::`
- ✅ `Engine/Core/Utils/GUIDHash.h` - 添加了警告注释

## 修复的函数调用

以下标准库函数调用已从 `std::` 改为 `::std::`：

- `std::abs` → `::std::abs`
- `std::sqrt` → `::std::sqrt`
- `std::sin` → `::std::sin`
- `std::cos` → `::std::cos`
- `std::atan2` → `::std::atan2`
- `std::asin` → `::std::asin`
- `std::acos` → `::std::acos`
- `std::clamp` → `::std::clamp`
- `std::max` → `::std::max`
- `std::min` → `::std::min`
- `std::swap` → `::std::swap`
- `std::memcpy` → `::std::memcpy`
- `std::memset` → `::std::memset`
- `std::copysign` → `::std::copysign`
- `std::string` → `::std::string`

## 注意事项

1. **GUIDHash.h**: 这个文件包含 `namespace std` 的定义，必须在 `Engine` 命名空间关闭之后包含。已添加警告注释。

2. **命名空间最佳实践**: 
   - 在 `Engine` 命名空间内，始终使用 `::std::` 而不是 `std::`
   - 这样可以避免命名空间冲突和解析歧义

3. **编译错误**: 如果仍然出现 `Engine::std` 错误，检查是否有文件在 `Engine` 命名空间内包含了 `GUIDHash.h` 或其他定义了 `namespace std` 的文件。

## 后续检查

如果编译错误仍然存在，请检查：
1. 是否有其他文件在 `Engine` 命名空间内使用了 `std::` 而没有改为 `::std::`
2. 是否有文件在 `Engine` 命名空间内包含了定义了 `namespace std` 的头文件
3. 是否有命名空间别名（如 `namespace fs = std::filesystem`）在 `Engine` 命名空间内导致问题

## 状态

✅ 所有已知的命名空间冲突已修复
⚠️ 如果编译错误仍然存在，可能需要进一步检查其他文件
