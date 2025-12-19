#pragma once

#include "Vector3d.h"
#include "Bounds.h"
#include <cmath>

namespace Engine {
namespace Math {

/**
 * @brief Ray (double precision)
 * 
 * Represents a ray with origin and direction.
 */
struct Ray {
    Vector3d origin;
    Vector3d direction;

    // Constructors
    Ray() : origin(Vector3d::zero), direction(Vector3d::forward) {}
    Ray(const Vector3d& origin, const Vector3d& direction) 
        : origin(origin), direction(direction.normalized()) {}

    // Get point at distance along ray
    Vector3d GetPoint(double distance) const {
        return origin + direction * distance;
    }

    // Intersect with plane (ax + by + cz + d = 0)
    bool IntersectPlane(const Vector3d& planeNormal, double planeDistance, double& t) const {
        double denom = Vector3d::dot(direction, planeNormal);
        if (::std::abs(denom) < 1e-9) {
            return false; // Ray is parallel to plane
        }

        t = -(Vector3d::dot(origin, planeNormal) + planeDistance) / denom;
        return t >= 0.0;
    }

    // Intersect with bounds
    bool IntersectBounds(const Bounds& bounds, double& tMin, double& tMax) const {
        Vector3d min = bounds.GetMin();
        Vector3d max = bounds.GetMax();

        double tmin = (min.x - origin.x) / direction.x;
        double tmax = (max.x - origin.x) / direction.x;

        if (tmin > tmax) ::std::swap(tmin, tmax);

        double tymin = (min.y - origin.y) / direction.y;
        double tymax = (max.y - origin.y) / direction.y;

        if (tymin > tymax) ::std::swap(tymin, tymax);

        if ((tmin > tymax) || (tymin > tmax)) {
            return false;
        }

        if (tymin > tmin) tmin = tymin;
        if (tymax < tmax) tmax = tymax;

        double tzmin = (min.z - origin.z) / direction.z;
        double tzmax = (max.z - origin.z) / direction.z;

        if (tzmin > tzmax) ::std::swap(tzmin, tzmax);

        if ((tmin > tzmax) || (tzmin > tmax)) {
            return false;
        }

        if (tzmin > tmin) tmin = tzmin;
        if (tzmax < tmax) tmax = tzmax;

        tMin = tmin;
        tMax = tmax;
        return true;
    }

    // Intersect with sphere
    bool IntersectSphere(const Vector3d& center, double radius, double& t) const {
        Vector3d oc = origin - center;
        double a = Vector3d::dot(direction, direction);
        double b = 2.0 * Vector3d::dot(oc, direction);
        double c = Vector3d::dot(oc, oc) - radius * radius;
        double discriminant = b * b - 4.0 * a * c;

        if (discriminant < 0.0) {
            return false;
        }

        double sqrtDiscriminant = ::std::sqrt(discriminant);
        double t1 = (-b - sqrtDiscriminant) / (2.0 * a);
        double t2 = (-b + sqrtDiscriminant) / (2.0 * a);

        if (t1 < 0.0 && t2 < 0.0) {
            return false; // Both intersections are behind the ray
        }

        t = (t1 >= 0.0) ? t1 : t2;
        return true;
    }
};

} // namespace Math
} // namespace Engine
