#pragma once

// Include standard library headers BEFORE Engine namespace
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef CreateWindow  // Undefine Windows macro to avoid conflict with our method name

#include "../PlatformAPI.h"

namespace Engine::Platform {

class WindowsPlatform : public IPlatform {
public:
    WindowsPlatform();
    ~WindowsPlatform() override;
    
    // 窗口管理
    WindowHandle CreateWindow(const WindowDesc& desc) override;
    void DestroyWindow(WindowHandle handle) override;
    void PollEvents() override;
    bool ShouldClose(WindowHandle handle) override;
    void SwapBuffers(WindowHandle handle) override;
    void GetWindowSize(WindowHandle handle, uint32_t& width, uint32_t& height) override;
    void SetWindowSize(WindowHandle handle, uint32_t width, uint32_t height) override;
    
    // 文件系统
    ::std::string GetPersistentDataPath() override;
    ::std::string GetStreamingAssetsPath() override;
    bool FileExists(const ::std::string& path) override;
    ::std::vector<uint8_t> ReadFile(const ::std::string& path) override;
    bool WriteFile(const ::std::string& path, const ::std::vector<uint8_t>& data) override;
    bool CreateDirectory(const ::std::string& path) override;
    bool DeleteFile(const ::std::string& path) override;
    ::std::vector<::std::string> ListFiles(const ::std::string& path) override;
    
    // 路径操作
    ::std::string NormalizePath(const ::std::string& path) override;
    ::std::string JoinPath(const ::std::string& a, const ::std::string& b) override;
    ::std::string GetDirectoryName(const ::std::string& path) override;
    ::std::string GetFileName(const ::std::string& path) override;
    ::std::string GetExtension(const ::std::string& path) override;
    
    // 线程
    ThreadHandle CreateThread(ThreadFunc func, void* data) override;
    void JoinThread(ThreadHandle handle) override;
    void DetachThread(ThreadHandle handle) override;
    void Sleep(uint32_t milliseconds) override;
    
    // 时间
    double GetTime() override;
    uint64_t GetTicks() override;
    double GetTickFrequency() override;
    
    // 系统信息
    PlatformType GetPlatformType() override { return PlatformType::Windows; }
    ::std::string GetPlatformName() override { return "Windows"; }
    ::std::string GetCPUName() override;
    int GetCPUCoreCount() override;
    size_t GetSystemMemoryMB() override;
    
    // 消息框
    void ShowMessageBox(const ::std::string& title, const ::std::string& message) override;
    
private:
    // 窗口数据结构
    struct WindowData {
        HWND hwnd;
        HDC hdc;
        bool shouldClose;
        WindowDesc desc;
    };
    
    // 线程数据结构
    struct ThreadData {
        ::std::thread thread;
        ThreadFunc func;
        void* userData;
    };
    
    // 辅助函数
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    WindowData* GetWindowData(HWND hwnd);
    ::std::string WideToUTF8(const ::std::wstring& wide);
    ::std::wstring UTF8ToWide(const ::std::string& utf8);
    
    // 性能计数器
    double m_tickFrequency;
    uint64_t m_startTicks;
    
    // 窗口管理
    ::std::mutex m_windowsMutex;
    ::std::vector<::std::unique_ptr<WindowData>> m_windows;
    
    // 线程管理
    ::std::mutex m_threadsMutex;
    ::std::vector<::std::unique_ptr<ThreadData>> m_threads;
};

} // namespace Engine::Platform
