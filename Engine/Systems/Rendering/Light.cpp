#include "Light.h"
#include "../../Core/GameObject/GameObject.h"

namespace Engine {
namespace Systems {
namespace Rendering {

Light::Light() {
}

Light::~Light() {
    OnDestroy();
}

void Light::OnCreate() {
    Core::Component::OnCreate();
}

void Light::OnDestroy() {
    Core::Component::OnDestroy();
}

} // namespace Rendering
} // namespace Systems
} // namespace Engine
