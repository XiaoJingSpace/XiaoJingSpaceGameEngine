#pragma once

#include "Vector3d.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Engine {
namespace Math {

/**
 * @brief Double precision quaternion for rotations
 * 
 * Provides quaternion operations with double precision.
 * Compatible with Unity Quaternion API for C# binding.
 */
struct Quaterniond {
    double x, y, z, w;

    // Constructors
    Quaterniond() : x(0.0), y(0.0), z(0.0), w(1.0) {}
    Quaterniond(double x, double y, double z, double w) : x(x), y(y), z(z), w(w) {}

    // Static constants
    static const Quaterniond identity;

    // Arithmetic operators
    Quaterniond operator*(const Quaterniond& other) const {
        return Quaterniond(
            w * other.x + x * other.w + y * other.z - z * other.y,
            w * other.y - x * other.z + y * other.w + z * other.x,
            w * other.z + x * other.y - y * other.x + z * other.w,
            w * other.w - x * other.x - y * other.y - z * other.z
        );
    }

    Quaterniond operator*(double scalar) const {
        return Quaterniond(x * scalar, y * scalar, z * scalar, w * scalar);
    }

    Quaterniond operator+(const Quaterniond& other) const {
        return Quaterniond(x + other.x, y + other.y, z + other.z, w + other.w);
    }

    Quaterniond operator-(const Quaterniond& other) const {
        return Quaterniond(x - other.x, y - other.y, z - other.z, w - other.w);
    }

    Quaterniond operator-() const {
        return Quaterniond(-x, -y, -z, -w);
    }

    // Comparison operators
    bool operator==(const Quaterniond& other) const {
        const double epsilon = 1e-9;
        return ::std::abs(x - other.x) < epsilon &&
               ::std::abs(y - other.y) < epsilon &&
               ::std::abs(z - other.z) < epsilon &&
               ::std::abs(w - other.w) < epsilon;
    }

    bool operator!=(const Quaterniond& other) const {
        return !(*this == other);
    }

    // Magnitude and normalization
    double magnitude() const {
        return ::std::sqrt(x * x + y * y + z * z + w * w);
    }

    double sqrMagnitude() const {
        return x * x + y * y + z * z + w * w;
    }

    Quaterniond normalized() const {
        double mag = magnitude();
        if (mag > 1e-9) {
            return *this / mag;
        }
        return Quaterniond::identity;
    }

    void normalize() {
        double mag = magnitude();
        if (mag > 1e-9) {
            *this /= mag;
        } else {
            *this = Quaterniond::identity;
        }
    }

    Quaterniond operator/(double scalar) const {
        double inv = 1.0 / scalar;
        return Quaterniond(x * inv, y * inv, z * inv, w * inv);
    }

    Quaterniond& operator/=(double scalar) {
        double inv = 1.0 / scalar;
        x *= inv;
        y *= inv;
        z *= inv;
        w *= inv;
        return *this;
    }

    // Inverse
    Quaterniond inverse() const {
        double magSq = sqrMagnitude();
        if (magSq > 1e-9) {
            return Quaterniond(-x, -y, -z, w) / magSq;
        }
        return Quaterniond::identity;
    }

    // Euler angles conversion
    Vector3d eulerAngles() const {
        // Convert quaternion to Euler angles (ZYX order)
        double sinr_cosp = 2.0 * (w * x + y * z);
        double cosr_cosp = 1.0 - 2.0 * (x * x + y * y);
        double roll = ::std::atan2(sinr_cosp, cosr_cosp);

        double sinp = 2.0 * (w * y - z * x);
        double pitch;
        if (::std::abs(sinp) >= 1.0) {
            pitch = ::std::copysign(M_PI / 2.0, sinp);
        } else {
            pitch = ::std::asin(sinp);
        }

        double siny_cosp = 2.0 * (w * z + x * y);
        double cosy_cosp = 1.0 - 2.0 * (y * y + z * z);
        double yaw = ::std::atan2(siny_cosp, cosy_cosp);

        return Vector3d(roll * 180.0 / M_PI, pitch * 180.0 / M_PI, yaw * 180.0 / M_PI);
    }

    // Static factory methods
    static Quaterniond fromEulerAngles(double x, double y, double z) {
        return fromEulerAngles(Vector3d(x, y, z));
    }

    static Quaterniond fromEulerAngles(const Vector3d& euler) {
        // Convert Euler angles to quaternion (ZYX order)
        double xRad = euler.x * M_PI / 180.0;
        double yRad = euler.y * M_PI / 180.0;
        double zRad = euler.z * M_PI / 180.0;

        double cy = ::std::cos(zRad * 0.5);
        double sy = ::std::sin(zRad * 0.5);
        double cp = ::std::cos(yRad * 0.5);
        double sp = ::std::sin(yRad * 0.5);
        double cr = ::std::cos(xRad * 0.5);
        double sr = ::std::sin(xRad * 0.5);

        return Quaterniond(
            sr * cp * cy - cr * sp * sy,
            cr * sp * cy + sr * cp * sy,
            cr * cp * sy - sr * sp * cy,
            cr * cp * cy + sr * sp * sy
        );
    }

    static Quaterniond angleAxis(double angle, const Vector3d& axis) {
        double halfAngle = angle * M_PI / 360.0;
        double s = ::std::sin(halfAngle);
        Vector3d normalizedAxis = axis.normalized();
        return Quaterniond(
            normalizedAxis.x * s,
            normalizedAxis.y * s,
            normalizedAxis.z * s,
            ::std::cos(halfAngle)
        );
    }

    static Quaterniond lookRotation(const Vector3d& forward, const Vector3d& up = Vector3d::up) {
        Vector3d f = forward.normalized();
        Vector3d u = up.normalized();
        Vector3d r = Vector3d::cross(u, f).normalized();
        u = Vector3d::cross(f, r);

        double trace = r.x + u.y + f.z;
        if (trace > 0.0) {
            double s = ::std::sqrt(trace + 1.0) * 2.0;
            return Quaterniond(
                (u.z - f.y) / s,
                (f.x - r.z) / s,
                (r.y - u.x) / s,
                0.25 * s
            );
        } else if (r.x > u.y && r.x > f.z) {
            double s = ::std::sqrt(1.0 + r.x - u.y - f.z) * 2.0;
            return Quaterniond(
                0.25 * s,
                (r.y + u.x) / s,
                (f.x + r.z) / s,
                (u.z - f.y) / s
            );
        } else if (u.y > f.z) {
            double s = ::std::sqrt(1.0 + u.y - r.x - f.z) * 2.0;
            return Quaterniond(
                (r.y + u.x) / s,
                0.25 * s,
                (f.y + u.z) / s,
                (f.x - r.z) / s
            );
        } else {
            double s = ::std::sqrt(1.0 + f.z - r.x - u.y) * 2.0;
            return Quaterniond(
                (f.x + r.z) / s,
                (f.y + u.z) / s,
                0.25 * s,
                (r.y - u.x) / s
            );
        }
    }

    static Quaterniond slerp(const Quaterniond& a, const Quaterniond& b, double t) {
        t = ::std::clamp(t, 0.0, 1.0);
        double dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;

        Quaterniond b2 = b;
        if (dot < 0.0) {
            b2 = -b;
            dot = -dot;
        }

        if (dot > 0.9995) {
            // Linear interpolation for very close quaternions
            return (a + (b2 - a) * t).normalized();
        }

        double theta = ::std::acos(::std::clamp(dot, -1.0, 1.0));
        double sinTheta = ::std::sin(theta);
        double w1 = ::std::sin((1.0 - t) * theta) / sinTheta;
        double w2 = ::std::sin(t * theta) / sinTheta;

        return a * w1 + b2 * w2;
    }

    static Quaterniond lerp(const Quaterniond& a, const Quaterniond& b, double t) {
        t = ::std::clamp(t, 0.0, 1.0);
        return (a + (b - a) * t).normalized();
    }

    // Rotate vector by quaternion
    Vector3d rotate(const Vector3d& v) const {
        Quaterniond qv(0.0, v.x, v.y, v.z);
        Quaterniond qConj = inverse();
        Quaterniond result = (*this) * qv * qConj;
        return Vector3d(result.x, result.y, result.z);
    }
};

// Static constant definitions
inline const Quaterniond Quaterniond::identity(0.0, 0.0, 0.0, 1.0);

} // namespace Math
} // namespace Engine
