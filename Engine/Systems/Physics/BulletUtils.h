#pragma once

#include "../../Core/Math/Math.h"
#include <btBulletDynamicsCommon.h>

namespace Engine {
namespace Systems {
namespace Physics {

/**
 * @brief Utility functions for converting between engine types and Bullet Physics types
 * 
 * All conversions use double precision to match the engine's coordinate system.
 */
namespace BulletUtils {

    // ========== Vector3 Conversions ==========
    
    /**
     * @brief Convert engine Vector3d to Bullet btVector3
     */
    inline btVector3 ToBullet(const Math::Vector3d& vec) {
        return btVector3(vec.x, vec.y, vec.z);
    }
    
    /**
     * @brief Convert Bullet btVector3 to engine Vector3d
     */
    inline Math::Vector3d FromBullet(const btVector3& vec) {
        return Math::Vector3d(vec.x(), vec.y(), vec.z());
    }
    
    // ========== Quaternion Conversions ==========
    
    /**
     * @brief Convert engine Quaterniond to Bullet btQuaternion
     */
    inline btQuaternion ToBullet(const Math::Quaterniond& quat) {
        return btQuaternion(quat.x, quat.y, quat.z, quat.w);
    }
    
    /**
     * @brief Convert Bullet btQuaternion to engine Quaterniond
     */
    inline Math::Quaterniond FromBullet(const btQuaternion& quat) {
        return Math::Quaterniond(quat.x(), quat.y(), quat.z(), quat.w());
    }
    
    // ========== Transform Conversions ==========
    
    /**
     * @brief Convert engine Transform to Bullet btTransform
     */
    inline btTransform ToBulletTransform(const Math::Vector3d& position, const Math::Quaterniond& rotation) {
        btTransform transform;
        transform.setOrigin(ToBullet(position));
        transform.setRotation(ToBullet(rotation));
        return transform;
    }
    
    /**
     * @brief Extract position and rotation from Bullet btTransform
     */
    inline void FromBulletTransform(const btTransform& transform, Math::Vector3d& position, Math::Quaterniond& rotation) {
        position = FromBullet(transform.getOrigin());
        rotation = FromBullet(transform.getRotation());
    }
    
    // ========== Force Mode Conversions ==========
    
    /**
     * @brief Convert engine ForceMode to Bullet btForceMode
     */
    inline btForceMode ToBulletForceMode(ForceMode mode) {
        switch (mode) {
            case ForceMode::Force:
                return btForceMode::BT_FORCE;
            case ForceMode::Acceleration:
                return btForceMode::BT_ACCELERATION;
            case ForceMode::Impulse:
                return btForceMode::BT_IMPULSE;
            case ForceMode::VelocityChange:
                return btForceMode::BT_VELOCITY_CHANGE;
            default:
                return btForceMode::BT_FORCE;
        }
    }
    
    // ========== Collision Detection Mode Conversions ==========
    
    /**
     * @brief Convert engine CollisionDetectionMode to Bullet collision flags
     */
    inline int ToBulletCollisionFlags(CollisionDetectionMode mode) {
        switch (mode) {
            case CollisionDetectionMode::Discrete:
                return 0;
            case CollisionDetectionMode::Continuous:
                return btCollisionObject::CF_CONTINUOUS_COLLISION_DETECTION;
            case CollisionDetectionMode::ContinuousDynamic:
                return btCollisionObject::CF_CONTINUOUS_COLLISION_DETECTION | 
                       btCollisionObject::CF_CONTINUOUS_DYNAMIC_WORLD_UPDATE;
            case CollisionDetectionMode::ContinuousSpeculative:
                return btCollisionObject::CF_CONTINUOUS_COLLISION_DETECTION |
                       btCollisionObject::CF_CONTINUOUS_DYNAMIC_WORLD_UPDATE |
                       btCollisionObject::CF_USE_CONTINUOUS_DYNAMIC_WORLD_UPDATE;
            default:
                return 0;
        }
    }
    
    // ========== Constraint Conversions ==========
    
    /**
     * @brief Convert engine RigidbodyConstraints to Bullet constraint flags
     */
    inline int ToBulletConstraints(RigidbodyConstraints constraints) {
        int flags = 0;
        
        if ((static_cast<uint32_t>(constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezePositionX)) != 0) {
            flags |= BT_CONSTRAINT_STOP_X;
        }
        if ((static_cast<uint32_t>(constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezePositionY)) != 0) {
            flags |= BT_CONSTRAINT_STOP_Y;
        }
        if ((static_cast<uint32_t>(constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezePositionZ)) != 0) {
            flags |= BT_CONSTRAINT_STOP_Z;
        }
        if ((static_cast<uint32_t>(constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezeRotationX)) != 0) {
            flags |= BT_CONSTRAINT_STOP_RX;
        }
        if ((static_cast<uint32_t>(constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezeRotationY)) != 0) {
            flags |= BT_CONSTRAINT_STOP_RY;
        }
        if ((static_cast<uint32_t>(constraints) & static_cast<uint32_t>(RigidbodyConstraints::FreezeRotationZ)) != 0) {
            flags |= BT_CONSTRAINT_STOP_RZ;
        }
        
        return flags;
    }

} // namespace BulletUtils

} // namespace Physics
} // namespace Systems
} // namespace Engine
