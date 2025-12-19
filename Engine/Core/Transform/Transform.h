#pragma once

#include "../Math/Math.h"
#include "../ECS/Component.h"
#include "../ECS/Types.h"
#include <vector>
#include <memory>
#include <algorithm>

namespace Engine {

class GameObject;

/**
 * @brief Transform component (double precision)
 * 
 * Represents position, rotation, and scale in 3D space.
 * Supports parent-child hierarchy relationships.
 */
struct Transform : public ECS::Component {
    // Position (double precision)
    Math::Vector3d position;
    Math::Vector3d localPosition;

    // Rotation
    Math::Quaterniond rotation;
    Math::Quaterniond localRotation;

    // Scale
    Math::Vector3d localScale;

    // Hierarchy
    Transform* parent = nullptr;
    std::vector<Transform*> children;

    // Constructors
    Transform() 
        : position(Math::Vector3d::zero)
        , localPosition(Math::Vector3d::zero)
        , rotation(Math::Quaterniond::identity)
        , localRotation(Math::Quaterniond::identity)
        , localScale(Math::Vector3d::one)
    {
    }

    Transform(const Math::Vector3d& pos, const Math::Quaterniond& rot, const Math::Vector3d& scale)
        : position(pos)
        , localPosition(pos)
        , rotation(rot)
        , localRotation(rot)
        , localScale(scale)
    {
    }

    // Component interface
    ECS::ComponentTypeId GetTypeId() const override {
        return ECS::GetComponentTypeId<Transform>();
    }

    // Matrix operations
    Math::Matrix4d GetLocalToWorldMatrix() const {
        Math::Matrix4d localMatrix = Math::Matrix4d::TRS(localPosition, localRotation, localScale);
        
        if (parent) {
            return parent->GetLocalToWorldMatrix() * localMatrix;
        }
        
        return localMatrix;
    }

    Math::Matrix4d GetWorldToLocalMatrix() const {
        return GetLocalToWorldMatrix().inverse();
    }

    // Transform operations
    void Translate(const Math::Vector3d& translation, bool localSpace = true) {
        if (localSpace) {
            localPosition += localRotation.rotate(translation);
        } else {
            localPosition += translation;
        }
        UpdateWorldTransform();
    }

    void Rotate(const Math::Vector3d& eulerAngles, bool localSpace = true) {
        Math::Quaterniond deltaRot = Math::Quaterniond::fromEulerAngles(eulerAngles);
        if (localSpace) {
            localRotation = localRotation * deltaRot;
        } else {
            localRotation = deltaRot * localRotation;
        }
        localRotation.normalize();
        UpdateWorldTransform();
    }

    void RotateAround(const Math::Vector3d& point, const Math::Vector3d& axis, double angle) {
        Math::Vector3d offset = position - point;
        Math::Quaterniond rot = Math::Quaterniond::angleAxis(angle, axis);
        offset = rot.rotate(offset);
        position = point + offset;
        rotation = rot * rotation;
        rotation.normalize();
        UpdateLocalTransform();
    }

    void LookAt(const Math::Vector3d& target, const Math::Vector3d& worldUp = Math::Vector3d::up) {
        Math::Vector3d forward = (target - position).normalized();
        rotation = Math::Quaterniond::lookRotation(forward, worldUp);
        UpdateLocalTransform();
    }

    // Direction vectors
    Math::Vector3d GetForward() const {
        return rotation.rotate(Math::Vector3d::forward);
    }

    Math::Vector3d GetRight() const {
        return rotation.rotate(Math::Vector3d::right);
    }

    Math::Vector3d GetUp() const {
        return rotation.rotate(Math::Vector3d::up);
    }

    // Hierarchy operations
    void SetParent(Transform* newParent, bool worldPositionStays = true) {
        // Remove from old parent
        if (parent) {
            auto& parentChildren = parent->children;
            parentChildren.erase(
                std::remove(parentChildren.begin(), parentChildren.end(), this),
                parentChildren.end()
            );
        }

        // Store world transform if needed
        Math::Vector3d worldPos = position;
        Math::Quaterniond worldRot = rotation;
        Math::Vector3d worldScale = GetWorldScale();

        // Set new parent
        parent = newParent;

        if (parent) {
            parent->children.push_back(this);
            
            if (worldPositionStays) {
                // Convert world transform to local
                Math::Matrix4d parentWorldToLocal = parent->GetWorldToLocalMatrix();
                Math::Matrix4d worldMatrix = Math::Matrix4d::TRS(worldPos, worldRot, worldScale);
                Math::Matrix4d localMatrix = parentWorldToLocal * worldMatrix;
                
                localPosition = localMatrix.extractPosition();
                localRotation = localMatrix.extractRotation();
                localScale = localMatrix.extractScale();
            }
        } else {
            // No parent, local = world
            localPosition = worldPos;
            localRotation = worldRot;
            localScale = worldScale;
        }

        UpdateWorldTransform();
    }

    Transform* GetChild(size_t index) const {
        if (index < children.size()) {
            return children[index];
        }
        return nullptr;
    }

    size_t GetChildCount() const {
        return children.size();
    }

    // Update transforms
    void UpdateWorldTransform() {
        if (parent) {
            Math::Matrix4d parentMatrix = parent->GetLocalToWorldMatrix();
            Math::Matrix4d localMatrix = Math::Matrix4d::TRS(localPosition, localRotation, localScale);
            Math::Matrix4d worldMatrix = parentMatrix * localMatrix;
            
            position = worldMatrix.extractPosition();
            rotation = worldMatrix.extractRotation();
        } else {
            position = localPosition;
            rotation = localRotation;
        }

        // Update children
        for (Transform* child : children) {
            if (child) {
                child->UpdateWorldTransform();
            }
        }
    }

    void UpdateLocalTransform() {
        if (parent) {
            Math::Matrix4d worldMatrix = Math::Matrix4d::TRS(position, rotation, GetWorldScale());
            Math::Matrix4d parentWorldToLocal = parent->GetWorldToLocalMatrix();
            Math::Matrix4d localMatrix = parentWorldToLocal * worldMatrix;
            
            localPosition = localMatrix.extractPosition();
            localRotation = localMatrix.extractRotation();
            localScale = localMatrix.extractScale();
        } else {
            localPosition = position;
            localRotation = rotation;
        }

        // Update children
        for (Transform* child : children) {
            if (child) {
                child->UpdateWorldTransform();
            }
        }
    }

private:
    Math::Vector3d GetWorldScale() const {
        if (parent) {
            Math::Vector3d parentScale = parent->GetWorldScale();
            return Math::Vector3d::scale(parentScale, localScale);
        }
        return localScale;
    }
};

} // namespace Engine
