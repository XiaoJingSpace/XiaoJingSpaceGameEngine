#pragma once

#include "Vector3d.h"
#include "Quaterniond.h"
#include <cmath>
#include <cstring>

namespace Engine {
namespace Math {

/**
 * @brief Double precision 4x4 matrix
 * 
 * Provides matrix operations with double precision.
 * Compatible with Unity Matrix4x4 API for C# binding.
 */
struct Matrix4d {
    // Column-major order (OpenGL style)
    // m[col][row] or m[column * 4 + row]
    double m[16];

    // Constructors
    Matrix4d() {
        setIdentity();
    }

    explicit Matrix4d(double diagonal) {
        setZero();
        m[0] = m[5] = m[10] = m[15] = diagonal;
    }

    Matrix4d(const double* data) {
        ::std::memcpy(m, data, 16 * sizeof(double));
    }

    // Access operators
    double& operator()(size_t row, size_t col) {
        return m[col * 4 + row];
    }

    const double& operator()(size_t row, size_t col) const {
        return m[col * 4 + row];
    }

    double& operator[](size_t index) {
        return m[index];
    }

    const double& operator[](size_t index) const {
        return m[index];
    }

    // Static constants
    static Matrix4d identity() {
        return Matrix4d(1.0);
    }

    static Matrix4d zero() {
        Matrix4d result;
        result.setZero();
        return result;
    }

    // Set methods
    void setIdentity() {
        setZero();
        m[0] = m[5] = m[10] = m[15] = 1.0;
    }

    void setZero() {
        ::std::memset(m, 0, 16 * sizeof(double));
    }

    // Matrix operations
    Matrix4d operator*(const Matrix4d& other) const {
        Matrix4d result;
        for (size_t i = 0; i < 4; ++i) {
            for (size_t j = 0; j < 4; ++j) {
                double sum = 0.0;
                for (size_t k = 0; k < 4; ++k) {
                    sum += (*this)(i, k) * other(k, j);
                }
                result(i, j) = sum;
            }
        }
        return result;
    }

    Vector3d operator*(const Vector3d& v) const {
        double x = m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12];
        double y = m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13];
        double z = m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14];
        return Vector3d(x, y, z);
    }

    Matrix4d operator*(double scalar) const {
        Matrix4d result;
        for (size_t i = 0; i < 16; ++i) {
            result.m[i] = m[i] * scalar;
        }
        return result;
    }

    // Transpose
    Matrix4d transposed() const {
        Matrix4d result;
        for (size_t i = 0; i < 4; ++i) {
            for (size_t j = 0; j < 4; ++j) {
                result(i, j) = (*this)(j, i);
            }
        }
        return result;
    }

    void transpose() {
        *this = transposed();
    }

    // Determinant
    double determinant() const {
        double a = m[0], b = m[1], c = m[2], d = m[3];
        double e = m[4], f = m[5], g = m[6], h = m[7];
        double i = m[8], j = m[9], k = m[10], l = m[11];
        double mm = m[12], n = m[13], o = m[14], p = m[15];

        return a * (f * (k * p - l * o) - g * (j * p - l * n) + h * (j * o - k * n)) -
               b * (e * (k * p - l * o) - g * (i * p - l * mm) + h * (i * o - k * mm)) +
               c * (e * (j * p - l * n) - f * (i * p - l * mm) + h * (i * n - j * mm)) -
               d * (e * (j * o - k * n) - f * (i * o - k * mm) + g * (i * n - j * mm));
    }

    // Inverse
    Matrix4d inverse() const {
        Matrix4d result;
        double det = determinant();
        if (::std::abs(det) < 1e-9) {
            return Matrix4d::identity();
        }

        double invDet = 1.0 / det;
        result.m[0] = (m[5] * (m[10] * m[15] - m[11] * m[14]) - m[6] * (m[9] * m[15] - m[11] * m[13]) + m[7] * (m[9] * m[14] - m[10] * m[13])) * invDet;
        result.m[1] = -(m[1] * (m[10] * m[15] - m[11] * m[14]) - m[2] * (m[9] * m[15] - m[11] * m[13]) + m[3] * (m[9] * m[14] - m[10] * m[13])) * invDet;
        result.m[2] = (m[1] * (m[6] * m[15] - m[7] * m[14]) - m[2] * (m[5] * m[15] - m[7] * m[13]) + m[3] * (m[5] * m[14] - m[6] * m[13])) * invDet;
        result.m[3] = -(m[1] * (m[6] * m[11] - m[7] * m[10]) - m[2] * (m[5] * m[11] - m[7] * m[9]) + m[3] * (m[5] * m[10] - m[6] * m[9])) * invDet;

        result.m[4] = -(m[4] * (m[10] * m[15] - m[11] * m[14]) - m[6] * (m[8] * m[15] - m[11] * m[12]) + m[7] * (m[8] * m[14] - m[10] * m[12])) * invDet;
        result.m[5] = (m[0] * (m[10] * m[15] - m[11] * m[14]) - m[2] * (m[8] * m[15] - m[11] * m[12]) + m[3] * (m[8] * m[14] - m[10] * m[12])) * invDet;
        result.m[6] = -(m[0] * (m[6] * m[15] - m[7] * m[14]) - m[2] * (m[4] * m[15] - m[7] * m[12]) + m[3] * (m[4] * m[14] - m[6] * m[12])) * invDet;
        result.m[7] = (m[0] * (m[6] * m[11] - m[7] * m[10]) - m[2] * (m[4] * m[11] - m[7] * m[8]) + m[3] * (m[4] * m[10] - m[6] * m[8])) * invDet;

        result.m[8] = (m[4] * (m[9] * m[15] - m[11] * m[13]) - m[5] * (m[8] * m[15] - m[11] * m[12]) + m[7] * (m[8] * m[13] - m[9] * m[12])) * invDet;
        result.m[9] = -(m[0] * (m[9] * m[15] - m[11] * m[13]) - m[1] * (m[8] * m[15] - m[11] * m[12]) + m[3] * (m[8] * m[13] - m[9] * m[12])) * invDet;
        result.m[10] = (m[0] * (m[5] * m[15] - m[7] * m[13]) - m[1] * (m[4] * m[15] - m[7] * m[12]) + m[3] * (m[4] * m[13] - m[5] * m[12])) * invDet;
        result.m[11] = -(m[0] * (m[5] * m[11] - m[7] * m[9]) - m[1] * (m[4] * m[11] - m[7] * m[8]) + m[3] * (m[4] * m[9] - m[5] * m[8])) * invDet;

        result.m[12] = -(m[4] * (m[9] * m[14] - m[10] * m[13]) - m[5] * (m[8] * m[14] - m[10] * m[12]) + m[6] * (m[8] * m[13] - m[9] * m[12])) * invDet;
        result.m[13] = (m[0] * (m[9] * m[14] - m[10] * m[13]) - m[1] * (m[8] * m[14] - m[10] * m[12]) + m[2] * (m[8] * m[13] - m[9] * m[12])) * invDet;
        result.m[14] = -(m[0] * (m[5] * m[14] - m[6] * m[13]) - m[1] * (m[4] * m[14] - m[6] * m[12]) + m[2] * (m[4] * m[13] - m[5] * m[12])) * invDet;
        result.m[15] = (m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8])) * invDet;

        return result;
    }

    // Static factory methods
    static Matrix4d translate(const Vector3d& translation) {
        Matrix4d result;
        result.setIdentity();
        result.m[12] = translation.x;
        result.m[13] = translation.y;
        result.m[14] = translation.z;
        return result;
    }

    static Matrix4d rotate(const Quaterniond& rotation) {
        Matrix4d result;
        double x = rotation.x, y = rotation.y, z = rotation.z, w = rotation.w;
        double x2 = x + x, y2 = y + y, z2 = z + z;
        double xx = x * x2, xy = x * y2, xz = x * z2;
        double yy = y * y2, yz = y * z2, zz = z * z2;
        double wx = w * x2, wy = w * y2, wz = w * z2;

        result.m[0] = 1.0 - (yy + zz);
        result.m[1] = xy + wz;
        result.m[2] = xz - wy;
        result.m[3] = 0.0;

        result.m[4] = xy - wz;
        result.m[5] = 1.0 - (xx + zz);
        result.m[6] = yz + wx;
        result.m[7] = 0.0;

        result.m[8] = xz + wy;
        result.m[9] = yz - wx;
        result.m[10] = 1.0 - (xx + yy);
        result.m[11] = 0.0;

        result.m[12] = 0.0;
        result.m[13] = 0.0;
        result.m[14] = 0.0;
        result.m[15] = 1.0;

        return result;
    }

    static Matrix4d scale(const Vector3d& scale) {
        Matrix4d result;
        result.setIdentity();
        result.m[0] = scale.x;
        result.m[5] = scale.y;
        result.m[10] = scale.z;
        return result;
    }

    static Matrix4d TRS(const Vector3d& translation, const Quaterniond& rotation, const Vector3d& scale) {
        return translate(translation) * rotate(rotation) * Matrix4d::scale(scale);
    }

    // Extract components
    Vector3d extractPosition() const {
        return Vector3d(m[12], m[13], m[14]);
    }

    Quaterniond extractRotation() const {
        // Extract rotation from matrix
        double trace = m[0] + m[5] + m[10];
        if (trace > 0.0) {
            double s = ::std::sqrt(trace + 1.0) * 2.0;
            return Quaterniond(
                (m[6] - m[9]) / s,
                (m[8] - m[2]) / s,
                (m[1] - m[4]) / s,
                0.25 * s
            );
        } else if (m[0] > m[5] && m[0] > m[10]) {
            double s = ::std::sqrt(1.0 + m[0] - m[5] - m[10]) * 2.0;
            return Quaterniond(
                0.25 * s,
                (m[1] + m[4]) / s,
                (m[8] + m[2]) / s,
                (m[6] - m[9]) / s
            );
        } else if (m[5] > m[10]) {
            double s = ::std::sqrt(1.0 + m[5] - m[0] - m[10]) * 2.0;
            return Quaterniond(
                (m[1] + m[4]) / s,
                0.25 * s,
                (m[6] + m[9]) / s,
                (m[8] - m[2]) / s
            );
        } else {
            double s = ::std::sqrt(1.0 + m[10] - m[0] - m[5]) * 2.0;
            return Quaterniond(
                (m[8] + m[2]) / s,
                (m[6] + m[9]) / s,
                0.25 * s,
                (m[1] - m[4]) / s
            );
        }
    }

    Vector3d extractScale() const {
        return Vector3d(
            Vector3d(m[0], m[1], m[2]).magnitude(),
            Vector3d(m[4], m[5], m[6]).magnitude(),
            Vector3d(m[8], m[9], m[10]).magnitude()
        );
    }
};

} // namespace Math
} // namespace Engine
