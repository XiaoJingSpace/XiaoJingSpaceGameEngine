#pragma once

#include "EditorAPI.h"
#include "../../Core/GameObject/GameObjectData.h"
#include <memory>
#include <vector>

namespace Engine {
namespace UI {

/**
 * @brief Clipboard Manager
 * 
 * Manages clipboard operations for GameObject Cut/Copy/Paste
 */
class ClipboardManager {
public:
    static ClipboardManager& GetInstance();
    
    /**
     * @brief Copy GameObject to clipboard
     */
    void Copy(EntityID entityId);
    
    /**
     * @brief Cut GameObject to clipboard (marks for deletion)
     */
    void Cut(EntityID entityId);
    
    /**
     * @brief Paste GameObject from clipboard
     * @return New entity ID, or 0 if failed
     */
    EntityID Paste();
    
    /**
     * @brief Check if clipboard has data
     */
    bool HasData() const { return clipboardData_ != nullptr; }
    
    /**
     * @brief Check if clipboard is in cut mode
     */
    bool IsCutMode() const { return isCutMode_; }
    
    /**
     * @brief Clear clipboard
     */
    void Clear();
    
    /**
     * @brief Get cut entity ID (for deletion after paste)
     */
    EntityID GetCutEntityId() const { return cutEntityId_; }

private:
    ClipboardManager() = default;
    ~ClipboardManager() = default;
    ClipboardManager(const ClipboardManager&) = delete;
    ClipboardManager& operator=(const ClipboardManager&) = delete;
    
    std::unique_ptr<Core::GameObjectData> clipboardData_;
    bool isCutMode_ = false;
    EntityID cutEntityId_ = 0;
};

} // namespace UI
} // namespace Engine
