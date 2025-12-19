#include "ClipboardManager.h"
#include "EditorAPI.h"
#include "SelectionManager.h"
#include "../../Core/GameObject/GameObjectSerializer.h"
#include "../../Core/GameObject/GameObject.h"
#include "../../Application/Application.h"
#include "../../Core/Log.h"

namespace Engine {
namespace UI {

ClipboardManager& ClipboardManager::GetInstance() {
    static ClipboardManager instance;
    return instance;
}

void ClipboardManager::Copy(EntityID entityId) {
    if (entityId == 0) {
        return;
    }
    
    // Get GameObject from EntityID
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return;
    }
    
    // Convert EntityID to GameObject
    Core::GameObject* gameObject = reinterpret_cast<Core::GameObject*>(entityId);
    if (!gameObject) {
        return;
    }
    
    // Serialize GameObject
    clipboardData_ = Core::GameObjectSerializer::Serialize(gameObject);
    isCutMode_ = false;
    cutEntityId_ = 0;
    
    if (clipboardData_) {
        Core::Log::InfoFmt("Copied GameObject: %s", gameObject->GetName().c_str());
    }
}

void ClipboardManager::Cut(EntityID entityId) {
    if (entityId == 0) {
        return;
    }
    
    // Copy first
    Copy(entityId);
    
    // Mark as cut mode
    isCutMode_ = true;
    cutEntityId_ = entityId;
    
    Core::Log::InfoFmt("Cut GameObject: %s", 
        reinterpret_cast<Core::GameObject*>(entityId)->GetName().c_str());
}

EntityID ClipboardManager::Paste() {
    if (!clipboardData_ || !clipboardData_) {
        return 0;
    }
    
    auto* scene = Application::Get().GetScene();
    if (!scene) {
        return 0;
    }
    
    // Create GameObject from clipboard data
    Core::GameObject* newGameObject = clipboardData_->CreateGameObject(scene, nullptr);
    if (!newGameObject) {
        Core::Log::Error("Failed to paste GameObject");
        return 0;
    }
    
    // Offset position slightly to avoid overlap
    auto* transform = newGameObject->GetTransform();
    if (transform) {
        transform->localPosition.x += 1.0;
        transform->localPosition.z += 1.0;
    }
    
    // Convert GameObject to EntityID
    EntityID newEntityId = static_cast<EntityID>(newGameObject->GetEntity());
    
    // Select the new GameObject
    SelectionManager::GetInstance().SetSelected(newEntityId);
    
    Core::Log::InfoFmt("Pasted GameObject: %s", newGameObject->GetName().c_str());
    
    return newEntityId;
}

void ClipboardManager::Clear() {
    clipboardData_.reset();
    isCutMode_ = false;
    cutEntityId_ = 0;
}

} // namespace UI
} // namespace Engine
