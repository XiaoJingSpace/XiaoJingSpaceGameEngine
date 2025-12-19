#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <functional>

// Ensure standard library headers are included before Engine namespace
// This prevents namespace resolution issues with MSVC

namespace Engine::Platform {

// 平台类型枚举
enum class PlatformType {
    Windows,
    Linux,
    macOS,
    Android,
    iOS,
    WebGL
};

// 窗口句柄（平台无关）
using WindowHandle = void*;

// 线程句柄（平台无关）
using ThreadHandle = void*;

// 线程函数类型
using ThreadFunc = ::std::function<void(void*)>;

// 窗口描述
struct WindowDesc {
    ::std::string title;
    uint32_t width;
    uint32_t height;
    bool fullscreen;
    bool resizable;
    bool vsync;
    
    WindowDesc()
        : title("Engine Window")
        , width(1280)
        , height(720)
        , fullscreen(false)
        , resizable(true)
        , vsync(true)
    {}
};

// 平台API接口
class IPlatform {
public:
    virtual ~IPlatform() = default;
    
    // 窗口管理
    virtual WindowHandle CreateWindow(const WindowDesc& desc) = 0;
    virtual void DestroyWindow(WindowHandle handle) = 0;
    virtual void PollEvents() = 0;
    virtual bool ShouldClose(WindowHandle handle) = 0;
    virtual void SwapBuffers(WindowHandle handle) = 0;
    virtual void GetWindowSize(WindowHandle handle, uint32_t& width, uint32_t& height) = 0;
    virtual void SetWindowSize(WindowHandle handle, uint32_t width, uint32_t height) = 0;
    
    // 文件系统
    virtual ::std::string GetPersistentDataPath() = 0;
    virtual ::std::string GetStreamingAssetsPath() = 0;
    virtual bool FileExists(const ::std::string& path) = 0;
    virtual ::std::vector<uint8_t> ReadFile(const ::std::string& path) = 0;
    virtual bool WriteFile(const ::std::string& path, const ::std::vector<uint8_t>& data) = 0;
    virtual bool CreateDirectory(const ::std::string& path) = 0;
    virtual bool DeleteFile(const ::std::string& path) = 0;
    virtual ::std::vector<::std::string> ListFiles(const ::std::string& path) = 0;
    
    // 路径操作
    virtual ::std::string NormalizePath(const ::std::string& path) = 0;
    virtual ::std::string JoinPath(const ::std::string& a, const ::std::string& b) = 0;
    virtual ::std::string GetDirectoryName(const ::std::string& path) = 0;
    virtual ::std::string GetFileName(const ::std::string& path) = 0;
    virtual ::std::string GetExtension(const ::std::string& path) = 0;
    
    // 线程
    virtual ThreadHandle CreateThread(ThreadFunc func, void* data) = 0;
    virtual void JoinThread(ThreadHandle handle) = 0;
    virtual void DetachThread(ThreadHandle handle) = 0;
    virtual void Sleep(uint32_t milliseconds) = 0;
    
    // 时间
    virtual double GetTime() = 0;  // 秒（高精度）
    virtual uint64_t GetTicks() = 0;  // 平台特定的tick计数
    virtual double GetTickFrequency() = 0;  // ticks per second
    
    // 系统信息
    virtual PlatformType GetPlatformType() = 0;
    virtual ::std::string GetPlatformName() = 0;
    virtual ::std::string GetCPUName() = 0;
    virtual int GetCPUCoreCount() = 0;
    virtual size_t GetSystemMemoryMB() = 0;
    
    // 消息框（可选）
    virtual void ShowMessageBox(const ::std::string& title, const ::std::string& message) = 0;
};

} // namespace Engine::Platform
