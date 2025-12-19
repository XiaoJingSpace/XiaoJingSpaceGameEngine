#pragma once

#include "Vector3d.h"
#include <cmath>

namespace Engine {
namespace Math {

/**
 * @brief Plane (double precision)
 * 
 * Represents a plane in 3D space using normal and distance.
 * Equation: normal.x * x + normal.y * y + normal.z * z + distance = 0
 */
struct Plane {
    Vector3d normal;
    double distance;

    // Constructors
    Plane() : normal(Vector3d::up), distance(0.0) {}
    Plane(const Vector3d& normal, double distance) 
        : normal(normal.normalized()), distance(distance) {}
    
    // Construct from three points
    Plane(const Vector3d& point1, const Vector3d& point2, const Vector3d& point3) {
        Vector3d v1 = point2 - point1;
        Vector3d v2 = point3 - point1;
        normal = Vector3d::cross(v1, v2).normalized();
        distance = -Vector3d::dot(normal, point1);
    }

    // Construct from normal and point
    static Plane FromNormalAndPoint(const Vector3d& normal, const Vector3d& point) {
        Vector3d n = normal.normalized();
        return Plane(n, -Vector3d::dot(n, point));
    }

    // Get distance from point to plane (signed)
    double GetDistanceToPoint(const Vector3d& point) const {
        return Vector3d::dot(normal, point) + distance;
    }

    // Check if point is on the positive side of plane
    bool GetSide(const Vector3d& point) const {
        return GetDistanceToPoint(point) > 0.0;
    }

    // Check if point is on plane (within epsilon)
    bool IsOnPlane(const Vector3d& point, double epsilon = 1e-6) const {
        return ::std::abs(GetDistanceToPoint(point)) < epsilon;
    }

    // Flip the plane (reverse normal)
    void Flip() {
        normal = -normal;
        distance = -distance;
    }

    // Get flipped plane
    Plane Flipped() const {
        return Plane(-normal, -distance);
    }

    // Translate plane by offset
    void Translate(const Vector3d& translation) {
        distance -= Vector3d::dot(normal, translation);
    }

    // Closest point on plane to given point
    Vector3d ClosestPointOnPlane(const Vector3d& point) const {
        double dist = GetDistanceToPoint(point);
        return point - normal * dist;
    }

    // Ray intersection
    bool Raycast(const Vector3d& origin, const Vector3d& direction, double& t) const {
        double denom = Vector3d::dot(direction, normal);
        if (::std::abs(denom) < 1e-9) {
            return false; // Ray is parallel to plane
        }

        t = -(Vector3d::dot(origin, normal) + distance) / denom;
        return t >= 0.0;
    }
};

} // namespace Math
} // namespace Engine
