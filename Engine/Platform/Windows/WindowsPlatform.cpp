// CRITICAL: Include standard library headers BEFORE any Engine headers
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <sstream>
#include <algorithm>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <memory>

// Include Windows headers
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef CreateWindow  // Undefine Windows macro to avoid conflict with our method name
#include <shlobj.h>
#include <psapi.h>
#include <fileapi.h>
#include <io.h>
#include <direct.h>

// Include Engine headers AFTER standard library
#include "WindowsPlatform.h"

namespace Engine::Platform {

WindowsPlatform::WindowsPlatform() {
    // 初始化性能计数器
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    m_tickFrequency = 1.0 / static_cast<double>(frequency.QuadPart);
    
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    m_startTicks = counter.QuadPart;
}

WindowsPlatform::~WindowsPlatform() {
    // 清理所有窗口
    ::std::lock_guard<::std::mutex> lock(m_windowsMutex);
    for (auto& window : m_windows) {
        if (window && window->hwnd) {
            DestroyWindow(window->hwnd);
        }
    }
    m_windows.clear();
}

WindowHandle WindowsPlatform::CreateWindow(const WindowDesc& desc) {
    ::std::lock_guard<::std::mutex> lock(m_windowsMutex);
    
    auto windowData = ::std::make_unique<WindowData>();
    windowData->desc = desc;
    windowData->shouldClose = false;
    
    // 注册窗口类
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"EngineWindow";
    
    static bool classRegistered = false;
    if (!classRegistered) {
        RegisterClassExW(&wc);
        classRegistered = true;
    }
    
    // 创建窗口
    DWORD style = WS_OVERLAPPEDWINDOW;
    if (desc.fullscreen) {
        style = WS_POPUP;
    }
    
    ::std::wstring titleWide = UTF8ToWide(desc.title);
    HWND hwnd = CreateWindowExW(
        0,
        L"EngineWindow",
        titleWide.c_str(),
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        static_cast<int>(desc.width),
        static_cast<int>(desc.height),
        nullptr,
        nullptr,
        GetModuleHandle(nullptr),
        windowData.get()
    );
    
    if (!hwnd) {
        return nullptr;
    }
    
    windowData->hwnd = hwnd;
    windowData->hdc = GetDC(hwnd);
    
    WindowHandle handle = windowData.get();
    m_windows.push_back(::std::move(windowData));
    
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    
    return handle;
}

void WindowsPlatform::DestroyWindow(WindowHandle handle) {
    if (!handle) return;
    
    ::std::lock_guard<::std::mutex> lock(m_windowsMutex);
    auto it = ::std::find_if(m_windows.begin(), m_windows.end(),
        [handle](const ::std::unique_ptr<WindowData>& w) {
            return w.get() == handle;
        });
    
    if (it != m_windows.end()) {
        WindowData* data = it->get();
        if (data->hdc) {
            ReleaseDC(data->hwnd, data->hdc);
        }
        ::DestroyWindow(data->hwnd);
        m_windows.erase(it);
    }
}

void WindowsPlatform::PollEvents() {
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

bool WindowsPlatform::ShouldClose(WindowHandle handle) {
    if (!handle) return true;
    
    ::std::lock_guard<::std::mutex> lock(m_windowsMutex);
    WindowData* data = static_cast<WindowData*>(handle);
    return data->shouldClose;
}

void WindowsPlatform::SwapBuffers(WindowHandle handle) {
    if (!handle) return;
    
    WindowData* data = static_cast<WindowData*>(handle);
    // 注意：实际的SwapBuffers应该在渲染API层实现
    // 这里只是占位
}

void WindowsPlatform::GetWindowSize(WindowHandle handle, uint32_t& width, uint32_t& height) {
    if (!handle) return;
    
    WindowData* data = static_cast<WindowData*>(handle);
    RECT rect;
    GetClientRect(data->hwnd, &rect);
    width = static_cast<uint32_t>(rect.right - rect.left);
    height = static_cast<uint32_t>(rect.bottom - rect.top);
}

void WindowsPlatform::SetWindowSize(WindowHandle handle, uint32_t width, uint32_t height) {
    if (!handle) return;
    
    WindowData* data = static_cast<WindowData*>(handle);
    RECT rect = { 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    SetWindowPos(data->hwnd, nullptr, 0, 0,
        rect.right - rect.left,
        rect.bottom - rect.top,
        SWP_NOMOVE | SWP_NOZORDER);
}

::std::string WindowsPlatform::GetPersistentDataPath() {
    wchar_t* path = nullptr;
    if (SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &path) == S_OK) {
        ::std::wstring widePath(path);
        CoTaskMemFree(path);
        ::std::string result = WideToUTF8(widePath);
        return NormalizePath(result + "\\XiaoJingEngine");
    }
    return "";
}

::std::string WindowsPlatform::GetStreamingAssetsPath() {
    char buffer[MAX_PATH];
    GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    ::std::string exePath = buffer;
    ::std::string dir = GetDirectoryName(exePath);
    return NormalizePath(dir + "\\Data");
}

bool WindowsPlatform::FileExists(const ::std::string& path) {
    ::std::wstring widePath = UTF8ToWide(path);
    DWORD attrs = GetFileAttributesW(widePath.c_str());
    return (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY));
}

::std::vector<uint8_t> WindowsPlatform::ReadFile(const ::std::string& path) {
    ::std::vector<uint8_t> result;
    ::std::wstring widePath = UTF8ToWide(path);
    
    HANDLE hFile = CreateFileW(widePath.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    
    if (hFile == INVALID_HANDLE_VALUE) {
        return result;
    }
    
    LARGE_INTEGER fileSize;
    if (GetFileSizeEx(hFile, &fileSize)) {
        result.resize(static_cast<size_t>(fileSize.QuadPart));
        DWORD bytesRead = 0;
        ::ReadFile(hFile, result.data(), static_cast<DWORD>(result.size()), &bytesRead, nullptr);
    }
    
    CloseHandle(hFile);
    return result;
}

bool WindowsPlatform::WriteFile(const ::std::string& path, const ::std::vector<uint8_t>& data) {
    ::std::wstring widePath = UTF8ToWide(path);
    
    HANDLE hFile = CreateFileW(widePath.c_str(), GENERIC_WRITE, 0,
        nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    
    if (hFile == INVALID_HANDLE_VALUE) {
        return false;
    }
    
    DWORD bytesWritten = 0;
    bool success = ::WriteFile(hFile, data.data(), static_cast<DWORD>(data.size()), &bytesWritten, nullptr);
    CloseHandle(hFile);
    
    return success && bytesWritten == data.size();
}

bool WindowsPlatform::CreateDirectory(const ::std::string& path) {
    ::std::wstring widePath = UTF8ToWide(path);
    return CreateDirectoryW(widePath.c_str(), nullptr) != 0 || GetLastError() == ERROR_ALREADY_EXISTS;
}

bool WindowsPlatform::DeleteFile(const ::std::string& path) {
    ::std::wstring widePath = UTF8ToWide(path);
    return ::DeleteFileW(widePath.c_str()) != 0;
}

::std::vector<::std::string> WindowsPlatform::ListFiles(const ::std::string& path) {
    ::std::vector<::std::string> result;
    ::std::wstring searchPath = UTF8ToWide(path + "\\*");
    
    WIN32_FIND_DATAW findData;
    HANDLE hFind = FindFirstFileW(searchPath.c_str(), &findData);
    
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                ::std::wstring fileName = findData.cFileName;
                result.push_back(WideToUTF8(fileName));
            }
        } while (FindNextFileW(hFind, &findData));
        FindClose(hFind);
    }
    
    return result;
}

::std::string WindowsPlatform::NormalizePath(const ::std::string& path) {
    ::std::string result = path;
    ::std::replace(result.begin(), result.end(), '/', '\\');
    return result;
}

::std::string WindowsPlatform::JoinPath(const ::std::string& a, const ::std::string& b) {
    ::std::string result = NormalizePath(a);
    if (!result.empty() && result.back() != '\\') {
        result += '\\';
    }
    result += NormalizePath(b);
    return result;
}

::std::string WindowsPlatform::GetDirectoryName(const ::std::string& path) {
    ::std::string normalized = NormalizePath(path);
    size_t pos = normalized.find_last_of('\\');
    if (pos != ::std::string::npos) {
        return normalized.substr(0, pos);
    }
    return "";
}

::std::string WindowsPlatform::GetFileName(const ::std::string& path) {
    ::std::string normalized = NormalizePath(path);
    size_t pos = normalized.find_last_of('\\');
    if (pos != ::std::string::npos) {
        return normalized.substr(pos + 1);
    }
    return normalized;
}

::std::string WindowsPlatform::GetExtension(const ::std::string& path) {
    ::std::string fileName = GetFileName(path);
    size_t pos = fileName.find_last_of('.');
    if (pos != ::std::string::npos) {
        return fileName.substr(pos);
    }
    return "";
}

ThreadHandle WindowsPlatform::CreateThread(ThreadFunc func, void* data) {
    ::std::lock_guard<::std::mutex> lock(m_threadsMutex);
    
    auto threadData = ::std::make_unique<ThreadData>();
    threadData->func = func;
    threadData->userData = data;
    threadData->thread = ::std::thread([threadData = threadData.get()]() {
        threadData->func(threadData->userData);
    });
    
    ThreadHandle handle = threadData.get();
    m_threads.push_back(::std::move(threadData));
    
    return handle;
}

void WindowsPlatform::JoinThread(ThreadHandle handle) {
    if (!handle) return;
    
    ::std::lock_guard<::std::mutex> lock(m_threadsMutex);
    ThreadData* data = static_cast<ThreadData*>(handle);
    if (data->thread.joinable()) {
        data->thread.join();
    }
}

void WindowsPlatform::DetachThread(ThreadHandle handle) {
    if (!handle) return;
    
    ::std::lock_guard<::std::mutex> lock(m_threadsMutex);
    ThreadData* data = static_cast<ThreadData*>(handle);
    if (data->thread.joinable()) {
        data->thread.detach();
    }
}

void WindowsPlatform::Sleep(uint32_t milliseconds) {
    ::Sleep(milliseconds);
}

double WindowsPlatform::GetTime() {
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return static_cast<double>(counter.QuadPart - m_startTicks) * m_tickFrequency;
}

uint64_t WindowsPlatform::GetTicks() {
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return counter.QuadPart;
}

double WindowsPlatform::GetTickFrequency() {
    return 1.0 / m_tickFrequency;
}

::std::string WindowsPlatform::GetCPUName() {
    int cpuInfo[4] = { -1 };
    char cpuBrand[0x40] = {};
    
    __cpuid(cpuInfo, 0x80000000);
    unsigned int nExIds = cpuInfo[0];
    
    for (unsigned int i = 0x80000000; i <= nExIds; ++i) {
        __cpuid(cpuInfo, i);
        if (i == 0x80000002)
            memcpy(cpuBrand, cpuInfo, sizeof(cpuInfo));
        else if (i == 0x80000003)
            memcpy(cpuBrand + 16, cpuInfo, sizeof(cpuInfo));
        else if (i == 0x80000004)
            memcpy(cpuBrand + 32, cpuInfo, sizeof(cpuInfo));
    }
    
    return ::std::string(cpuBrand);
}

int WindowsPlatform::GetCPUCoreCount() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    return static_cast<int>(sysInfo.dwNumberOfProcessors);
}

size_t WindowsPlatform::GetSystemMemoryMB() {
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    return static_cast<size_t>(memInfo.ullTotalPhys / (1024 * 1024));
}

void WindowsPlatform::ShowMessageBox(const ::std::string& title, const ::std::string& message) {
    ::std::wstring titleWide = UTF8ToWide(title);
    ::std::wstring messageWide = UTF8ToWide(message);
    MessageBoxW(nullptr, messageWide.c_str(), titleWide.c_str(), MB_OK | MB_ICONINFORMATION);
}

LRESULT CALLBACK WindowsPlatform::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    WindowsPlatform* platform = nullptr;
    
    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        platform = static_cast<WindowsPlatform*>(cs->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(platform));
    } else {
        platform = reinterpret_cast<WindowsPlatform*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }
    
    if (platform) {
        WindowData* data = platform->GetWindowData(hwnd);
        if (data) {
            switch (uMsg) {
            case WM_CLOSE:
                data->shouldClose = true;
                return 0;
            case WM_SIZE:
                // 窗口大小改变
                return 0;
            }
        }
    }
    
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

WindowsPlatform::WindowData* WindowsPlatform::GetWindowData(HWND hwnd) {
    ::std::lock_guard<::std::mutex> lock(m_windowsMutex);
    for (auto& window : m_windows) {
        if (window && window->hwnd == hwnd) {
            return window.get();
        }
    }
    return nullptr;
}

::std::string WindowsPlatform::WideToUTF8(const ::std::wstring& wide) {
    if (wide.empty()) return "";
    
    int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    ::std::string result(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, &result[0], size, nullptr, nullptr);
    result.resize(size - 1);  // 移除null终止符
    return result;
}

::std::wstring WindowsPlatform::UTF8ToWide(const ::std::string& utf8) {
    if (utf8.empty()) return L"";
    
    int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    ::std::wstring result(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &result[0], size);
    result.resize(size - 1);  // 移除null终止符
    return result;
}

} // namespace Engine::Platform
