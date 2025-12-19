#pragma once

#include "PlatformAPI.h"
#include <memory>

namespace Engine::Platform {

// 平台管理器（单例）
class PlatformManager {
public:
    static PlatformManager& GetInstance();
    
    // 初始化平台（根据当前编译平台自动选择）
    bool Initialize();
    
    // 清理平台
    void Shutdown();
    
    // 获取当前平台实例
    IPlatform* GetPlatform() const { return m_platform.get(); }
    
    // 检查平台是否已初始化
    bool IsInitialized() const { return m_platform != nullptr; }
    
private:
    PlatformManager() = default;
    ~PlatformManager() = default;
    PlatformManager(const PlatformManager&) = delete;
    PlatformManager& operator=(const PlatformManager&) = delete;
    
    std::unique_ptr<IPlatform> m_platform;
};

// 便捷宏
#define PLATFORM Engine::Platform::PlatformManager::GetInstance().GetPlatform()

} // namespace Engine::Platform
