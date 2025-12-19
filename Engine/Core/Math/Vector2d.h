#pragma once

#include <cmath>
#include <algorithm>

namespace Engine {
namespace Math {

/**
 * @brief Double precision 2D vector
 * 
 * Provides all standard vector operations with double precision.
 * Compatible with Unity Vector2 API for C# binding.
 */
struct Vector2d {
    double x, y;

    // Constructors
    Vector2d() : x(0.0), y(0.0) {}
    Vector2d(double x, double y) : x(x), y(y) {}
    explicit Vector2d(double scalar) : x(scalar), y(scalar) {}

    // Static constants
    static const Vector2d zero;
    static const Vector2d one;
    static const Vector2d up;
    static const Vector2d down;
    static const Vector2d right;
    static const Vector2d left;

    // Arithmetic operators
    Vector2d operator+(const Vector2d& other) const {
        return Vector2d(x + other.x, y + other.y);
    }

    Vector2d operator-(const Vector2d& other) const {
        return Vector2d(x - other.x, y - other.y);
    }

    Vector2d operator*(double scalar) const {
        return Vector2d(x * scalar, y * scalar);
    }

    Vector2d operator/(double scalar) const {
        double inv = 1.0 / scalar;
        return Vector2d(x * inv, y * inv);
    }

    Vector2d operator-() const {
        return Vector2d(-x, -y);
    }

    // Assignment operators
    Vector2d& operator+=(const Vector2d& other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    Vector2d& operator-=(const Vector2d& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    Vector2d& operator*=(double scalar) {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    Vector2d& operator/=(double scalar) {
        double inv = 1.0 / scalar;
        x *= inv;
        y *= inv;
        return *this;
    }

    // Comparison operators
    bool operator==(const Vector2d& other) const {
        const double epsilon = 1e-9;
        return ::std::abs(x - other.x) < epsilon &&
               ::std::abs(y - other.y) < epsilon;
    }

    bool operator!=(const Vector2d& other) const {
        return !(*this == other);
    }

    // Access operators
    double& operator[](size_t index) {
        return (&x)[index];
    }

    const double& operator[](size_t index) const {
        return (&x)[index];
    }

    // Magnitude and normalization
    double magnitude() const {
        return ::std::sqrt(x * x + y * y);
    }

    double sqrMagnitude() const {
        return x * x + y * y;
    }

    Vector2d normalized() const {
        double mag = magnitude();
        if (mag > 1e-9) {
            return *this / mag;
        }
        return Vector2d::zero;
    }

    void normalize() {
        double mag = magnitude();
        if (mag > 1e-9) {
            *this /= mag;
        } else {
            *this = Vector2d::zero;
        }
    }

    // Static utility functions
    static double dot(const Vector2d& a, const Vector2d& b) {
        return a.x * b.x + a.y * b.y;
    }

    static double distance(const Vector2d& a, const Vector2d& b) {
        return (a - b).magnitude();
    }

    static double sqrDistance(const Vector2d& a, const Vector2d& b) {
        return (a - b).sqrMagnitude();
    }

    static Vector2d lerp(const Vector2d& a, const Vector2d& b, double t) {
        t = ::std::clamp(t, 0.0, 1.0);
        return a + (b - a) * t;
    }

    static Vector2d max(const Vector2d& a, const Vector2d& b) {
        return Vector2d(
            ::std::max(a.x, b.x),
            ::std::max(a.y, b.y)
        );
    }

    static Vector2d min(const Vector2d& a, const Vector2d& b) {
        return Vector2d(
            ::std::min(a.x, b.x),
            ::std::min(a.y, b.y)
        );
    }

    static Vector2d scale(const Vector2d& a, const Vector2d& b) {
        return Vector2d(a.x * b.x, a.y * b.y);
    }
};

// Static constant definitions
inline const Vector2d Vector2d::zero(0.0, 0.0);
inline const Vector2d Vector2d::one(1.0, 1.0);
inline const Vector2d Vector2d::up(0.0, 1.0);
inline const Vector2d Vector2d::down(0.0, -1.0);
inline const Vector2d Vector2d::right(1.0, 0.0);
inline const Vector2d Vector2d::left(-1.0, 0.0);

// Scalar multiplication (scalar * vector)
inline Vector2d operator*(double scalar, const Vector2d& vec) {
    return vec * scalar;
}

} // namespace Math
} // namespace Engine
