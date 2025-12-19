#include "RigidbodyMotionState.h"
#include "Rigidbody.h"
#include "BulletUtils.h"
#include "../../Core/Transform/Transform.h"

namespace Engine {
namespace Systems {
namespace Physics {

RigidbodyMotionState::RigidbodyMotionState(Rigidbody* rigidbody)
    : m_rigidbody(rigidbody)
    , m_position(Math::Vector3d::zero)
    , m_rotation(Math::Quaterniond::identity)
{
}

void RigidbodyMotionState::getWorldTransform(btTransform& worldTrans) const {
    if (m_rigidbody && m_rigidbody->GetGameObject()) {
        Transform* transform = m_rigidbody->GetGameObject()->GetTransform();
        if (transform) {
            worldTrans.setOrigin(BulletUtils::ToBullet(transform->position));
            worldTrans.setRotation(BulletUtils::ToBullet(transform->rotation));
            return;
        }
    }
    
    // Fallback to cached values
    worldTrans.setOrigin(BulletUtils::ToBullet(m_position));
    worldTrans.setRotation(BulletUtils::ToBullet(m_rotation));
}

void RigidbodyMotionState::setWorldTransform(const btTransform& worldTrans) {
    BulletUtils::FromBulletTransform(worldTrans, m_position, m_rotation);
    
    // Update Transform component if available
    if (m_rigidbody && m_rigidbody->GetGameObject()) {
        Transform* transform = m_rigidbody->GetGameObject()->GetTransform();
        if (transform) {
            transform->position = m_position;
            transform->rotation = m_rotation;
            transform->UpdateLocalTransform();
        }
    }
}

void RigidbodyMotionState::SetPosition(const Math::Vector3d& position) {
    m_position = position;
}

void RigidbodyMotionState::SetRotation(const Math::Quaterniond& rotation) {
    m_rotation = rotation;
}

} // namespace Physics
} // namespace Systems
} // namespace Engine
