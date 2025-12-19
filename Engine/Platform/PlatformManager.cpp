#include "PlatformManager.h"

#ifdef _WIN32
#include "Windows/WindowsPlatform.h"
#elif defined(__linux__)
#include "Linux/LinuxPlatform.h"
#elif defined(__APPLE__)
#include "macOS/macOSPlatform.h"
#endif

namespace Engine::Platform {

PlatformManager& PlatformManager::GetInstance() {
    static PlatformManager instance;
    return instance;
}

bool PlatformManager::Initialize() {
    if (m_platform) {
        return true;  // 已经初始化
    }
    
#ifdef _WIN32
    m_platform = ::std::make_unique<WindowsPlatform>();
#elif defined(__linux__)
    m_platform = ::std::make_unique<LinuxPlatform>();
#elif defined(__APPLE__)
    m_platform = ::std::make_unique<macOSPlatform>();
#else
    #error "Unsupported platform"
#endif
    
    return m_platform != nullptr;
}

void PlatformManager::Shutdown() {
    m_platform.reset();
}

} // namespace Engine::Platform
