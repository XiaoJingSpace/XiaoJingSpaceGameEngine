#pragma once

#include "Vector2d.h"

namespace Engine {
namespace Math {

/**
 * @brief Rect - 2D矩形（双精度）
 */
struct Rect {
    double x, y;        // 左下角位置
    double width, height; // 宽度和高度
    
    Rect() : x(0.0), y(0.0), width(0.0), height(0.0) {}
    Rect(double x, double y, double width, double height) 
        : x(x), y(y), width(width), height(height) {}
    
    // 获取最小点（左下角）
    Vector2d GetMin() const { return Vector2d(x, y); }
    
    // 获取最大点（右上角）
    Vector2d GetMax() const { return Vector2d(x + width, y + height); }
    
    // 获取中心点
    Vector2d GetCenter() const { return Vector2d(x + width * 0.5, y + height * 0.5); }
    
    // 获取尺寸
    Vector2d GetSize() const { return Vector2d(width, height); }
    
    // 检查点是否在矩形内
    bool Contains(const Vector2d& point) const {
        return point.x >= x && point.x <= x + width &&
               point.y >= y && point.y <= y + height;
    }
    
    // 检查矩形是否相交
    bool Intersects(const Rect& other) const {
        return x < other.x + other.width && x + width > other.x &&
               y < other.y + other.height && y + height > other.y;
    }
};

} // namespace Math
} // namespace Engine
