#pragma once

#include <cmath>
#include <algorithm>

namespace Engine {
namespace Math {

/**
 * @brief Double precision 3D vector
 * 
 * Provides all standard vector operations with double precision.
 * Compatible with Unity Vector3 API for C# binding.
 */
struct Vector3d {
    double x, y, z;

    // Constructors
    Vector3d() : x(0.0), y(0.0), z(0.0) {}
    Vector3d(double x, double y, double z) : x(x), y(y), z(z) {}
    explicit Vector3d(double scalar) : x(scalar), y(scalar), z(scalar) {}

    // Static constants
    static const Vector3d zero;
    static const Vector3d one;
    static const Vector3d forward;
    static const Vector3d back;
    static const Vector3d up;
    static const Vector3d down;
    static const Vector3d right;
    static const Vector3d left;

    // Arithmetic operators
    Vector3d operator+(const Vector3d& other) const {
        return Vector3d(x + other.x, y + other.y, z + other.z);
    }

    Vector3d operator-(const Vector3d& other) const {
        return Vector3d(x - other.x, y - other.y, z - other.z);
    }

    Vector3d operator*(double scalar) const {
        return Vector3d(x * scalar, y * scalar, z * scalar);
    }

    Vector3d operator/(double scalar) const {
        double inv = 1.0 / scalar;
        return Vector3d(x * inv, y * inv, z * inv);
    }

    Vector3d operator-() const {
        return Vector3d(-x, -y, -z);
    }

    // Assignment operators
    Vector3d& operator+=(const Vector3d& other) {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }

    Vector3d& operator-=(const Vector3d& other) {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        return *this;
    }

    Vector3d& operator*=(double scalar) {
        x *= scalar;
        y *= scalar;
        z *= scalar;
        return *this;
    }

    Vector3d& operator/=(double scalar) {
        double inv = 1.0 / scalar;
        x *= inv;
        y *= inv;
        z *= inv;
        return *this;
    }

    // Comparison operators
    bool operator==(const Vector3d& other) const {
        const double epsilon = 1e-9;
        return ::std::abs(x - other.x) < epsilon &&
               ::std::abs(y - other.y) < epsilon &&
               ::std::abs(z - other.z) < epsilon;
    }

    bool operator!=(const Vector3d& other) const {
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
        return ::std::sqrt(x * x + y * y + z * z);
    }

    double sqrMagnitude() const {
        return x * x + y * y + z * z;
    }

    Vector3d normalized() const {
        double mag = magnitude();
        if (mag > 1e-9) {
            return *this / mag;
        }
        return Vector3d::zero;
    }

    void normalize() {
        double mag = magnitude();
        if (mag > 1e-9) {
            *this /= mag;
        } else {
            *this = Vector3d::zero;
        }
    }

    // Static utility functions
    static double dot(const Vector3d& a, const Vector3d& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    static Vector3d cross(const Vector3d& a, const Vector3d& b) {
        return Vector3d(
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        );
    }

    static double distance(const Vector3d& a, const Vector3d& b) {
        return (a - b).magnitude();
    }

    static double sqrDistance(const Vector3d& a, const Vector3d& b) {
        return (a - b).sqrMagnitude();
    }

    static Vector3d lerp(const Vector3d& a, const Vector3d& b, double t) {
        t = ::std::clamp(t, 0.0, 1.0);
        return a + (b - a) * t;
    }

    static Vector3d slerp(const Vector3d& a, const Vector3d& b, double t) {
        // Spherical linear interpolation
        t = ::std::clamp(t, 0.0, 1.0);
        double dot = Vector3d::dot(a.normalized(), b.normalized());
        dot = ::std::clamp(dot, -1.0, 1.0);
        double theta = ::std::acos(dot) * t;
        Vector3d relative = (b - a * dot).normalized();
        return a * ::std::cos(theta) + relative * ::std::sin(theta);
    }

    static Vector3d max(const Vector3d& a, const Vector3d& b) {
        return Vector3d(
            ::std::max(a.x, b.x),
            ::std::max(a.y, b.y),
            ::std::max(a.z, b.z)
        );
    }

    static Vector3d min(const Vector3d& a, const Vector3d& b) {
        return Vector3d(
            ::std::min(a.x, b.x),
            ::std::min(a.y, b.y),
            ::std::min(a.z, b.z)
        );
    }

    static Vector3d scale(const Vector3d& a, const Vector3d& b) {
        return Vector3d(a.x * b.x, a.y * b.y, a.z * b.z);
    }
};

// Static constant definitions
inline const Vector3d Vector3d::zero(0.0, 0.0, 0.0);
inline const Vector3d Vector3d::one(1.0, 1.0, 1.0);
inline const Vector3d Vector3d::forward(0.0, 0.0, 1.0);
inline const Vector3d Vector3d::back(0.0, 0.0, -1.0);
inline const Vector3d Vector3d::up(0.0, 1.0, 0.0);
inline const Vector3d Vector3d::down(0.0, -1.0, 0.0);
inline const Vector3d Vector3d::right(1.0, 0.0, 0.0);
inline const Vector3d Vector3d::left(-1.0, 0.0, 0.0);

// Scalar multiplication (scalar * vector)
inline Vector3d operator*(double scalar, const Vector3d& vec) {
    return vec * scalar;
}

} // namespace Math
} // namespace Engine
