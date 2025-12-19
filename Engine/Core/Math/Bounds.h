#pragma once

#include "Vector3d.h"
#include <algorithm>
#include <cmath>

namespace Engine {
namespace Math {

/**
 * @brief Axis-aligned bounding box (double precision)
 * 
 * Represents a bounding box with min and max corners.
 */
struct Bounds {
    Vector3d center;
    Vector3d size;

    // Constructors
    Bounds() : center(Vector3d::zero), size(Vector3d::zero) {}
    Bounds(const Vector3d& center, const Vector3d& size) : center(center), size(size) {}

    // Get min and max corners
    Vector3d GetMin() const {
        return center - size * 0.5;
    }

    Vector3d GetMax() const {
        return center + size * 0.5;
    }

    // Check if point is inside bounds
    bool Contains(const Vector3d& point) const {
        Vector3d min = GetMin();
        Vector3d max = GetMax();
        return point.x >= min.x && point.x <= max.x &&
               point.y >= min.y && point.y <= max.y &&
               point.z >= min.z && point.z <= max.z;
    }

    // Check if bounds intersect
    bool Intersects(const Bounds& other) const {
        Vector3d min1 = GetMin();
        Vector3d max1 = GetMax();
        Vector3d min2 = other.GetMin();
        Vector3d max2 = other.GetMax();

        return min1.x <= max2.x && max1.x >= min2.x &&
               min1.y <= max2.y && max1.y >= min2.y &&
               min1.z <= max2.z && max1.z >= min2.z;
    }

    // Expand bounds to include point
    void Encapsulate(const Vector3d& point) {
        Vector3d min = GetMin();
        Vector3d max = GetMax();

        min.x = ::std::min(min.x, point.x);
        min.y = ::std::min(min.y, point.y);
        min.z = ::std::min(min.z, point.z);

        max.x = ::std::max(max.x, point.x);
        max.y = ::std::max(max.y, point.y);
        max.z = ::std::max(max.z, point.z);

        center = (min + max) * 0.5;
        size = max - min;
    }

    // Expand bounds to include other bounds
    void Encapsulate(const Bounds& other) {
        Vector3d min1 = GetMin();
        Vector3d max1 = GetMax();
        Vector3d min2 = other.GetMin();
        Vector3d max2 = other.GetMax();

        Vector3d min(
            ::std::min(min1.x, min2.x),
            ::std::min(min1.y, min2.y),
            ::std::min(min1.z, min2.z)
        );

        Vector3d max(
            ::std::max(max1.x, max2.x),
            ::std::max(max1.y, max2.y),
            ::std::max(max1.z, max2.z)
        );

        center = (min + max) * 0.5;
        size = max - min;
    }

    // Get closest point on bounds to given point
    Vector3d ClosestPoint(const Vector3d& point) const {
        Vector3d min = GetMin();
        Vector3d max = GetMax();

        return Vector3d(
            ::std::clamp(point.x, min.x, max.x),
            ::std::clamp(point.y, min.y, max.y),
            ::std::clamp(point.z, min.z, max.z)
        );
    }

    // Get squared distance to point
    double SqrDistance(const Vector3d& point) const {
        Vector3d closest = ClosestPoint(point);
        return Vector3d::sqrDistance(point, closest);
    }

    // Get distance to point
    double Distance(const Vector3d& point) const {
        return ::std::sqrt(SqrDistance(point));
    }
};

} // namespace Math
} // namespace Engine
