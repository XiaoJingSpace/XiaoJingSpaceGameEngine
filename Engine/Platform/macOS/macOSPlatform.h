#pragma once

#include "../PlatformAPI.h"
#include <string>
#include <vector>
#include <thread>
#include <mutex>

#ifdef __APPLE__
#include <Cocoa/Cocoa.h>
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#endif

namespace Engine::Platform {

class macOSPlatform : public IPlatform {
public:
    macOSPlatform();
    ~macOSPlatform() override;
    
    // Window management
    WindowHandle CreateWindow(const WindowDesc& desc) override;
    void DestroyWindow(WindowHandle handle) override;
    void PollEvents() override;
    bool ShouldClose(WindowHandle handle) override;
    void SwapBuffers(WindowHandle handle) override;
    void GetWindowSize(WindowHandle handle, uint32_t& width, uint32_t& height) override;
    void SetWindowSize(WindowHandle handle, uint32_t width, uint32_t height) override;
    
    // File system
    std::string GetPersistentDataPath() override;
    std::string GetStreamingAssetsPath() override;
    bool FileExists(const std::string& path) override;
    std::vector<uint8_t> ReadFile(const std::string& path) override;
    bool WriteFile(const std::string& path, const std::vector<uint8_t>& data) override;
    bool CreateDirectory(const std::string& path) override;
    bool DeleteFile(const std::string& path) override;
    std::vector<std::string> ListFiles(const std::string& path) override;
    
    // Path operations
    std::string NormalizePath(const std::string& path) override;
    std::string JoinPath(const std::string& a, const std::string& b) override;
    std::string GetDirectoryName(const std::string& path) override;
    std::string GetFileName(const std::string& path) override;
    std::string GetExtension(const std::string& path) override;
    
    // Threading
    ThreadHandle CreateThread(ThreadFunc func, void* data) override;
    void JoinThread(ThreadHandle handle) override;
    void DetachThread(ThreadHandle handle) override;
    void Sleep(uint32_t milliseconds) override;
    
    // Time
    double GetTime() override;
    uint64_t GetTicks() override;
    double GetTickFrequency() override;
    
    // System info
    PlatformType GetPlatformType() override { return PlatformType::macOS; }
    std::string GetPlatformName() override { return "macOS"; }
    std::string GetCPUName() override;
    int GetCPUCoreCount() override;
    size_t GetSystemMemoryMB() override;
    
    // Message box
    void ShowMessageBox(const std::string& title, const std::string& message) override;
    
private:
#ifdef __APPLE__
    struct WindowData {
        NSWindow* window;
        NSOpenGLContext* context;
        bool shouldClose;
        WindowDesc desc;
    };
#else
    struct WindowData {
        void* window;
        void* context;
        bool shouldClose;
        WindowDesc desc;
    };
#endif
    
    struct ThreadData {
        std::thread thread;
        ThreadFunc func;
        void* userData;
    };
    
    std::mutex m_windowsMutex;
    std::vector<std::unique_ptr<WindowData>> m_windows;
    
    std::mutex m_threadsMutex;
    std::vector<std::unique_ptr<ThreadData>> m_threads;
    
    // Time
    uint64_t m_startTicks;
    double m_tickFrequency;
    
    // Helper functions
    static std::string NSStringToUTF8(NSString* nsString);
    static NSString* UTF8ToNSString(const std::string& utf8);
};

} // namespace Engine::Platform
