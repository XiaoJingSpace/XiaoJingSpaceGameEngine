#include "LinuxPlatform.h"
#include "../../Core/Log.h"
#include <unistd.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fstream>
#include <algorithm>
#include <cstring>
#include <pwd.h>
#include <fstream>
#include <sstream>

namespace Engine::Platform {

LinuxPlatform::LinuxPlatform()
    : m_display(nullptr)
    , m_startTicks(0)
    , m_tickFrequency(1.0 / 1000000.0)  // Microseconds
{
    // Open X11 display
    m_display = XOpenDisplay(nullptr);
    if (!m_display) {
        Core::Log::Error("LinuxPlatform: Failed to open X11 display");
    }
    
    // Initialize time
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    m_startTicks = static_cast<uint64_t>(tv.tv_sec) * 1000000ULL + static_cast<uint64_t>(tv.tv_usec);
}

LinuxPlatform::~LinuxPlatform() {
    // Destroy all windows
    std::lock_guard<std::mutex> lock(m_windowsMutex);
    for (auto& window : m_windows) {
        if (window && window->window) {
            if (window->context) {
                glXMakeCurrent(window->display, None, nullptr);
                glXDestroyContext(window->display, window->context);
            }
            XDestroyWindow(window->display, window->window);
        }
    }
    m_windows.clear();
    
    // Close display
    if (m_display) {
        XCloseDisplay(m_display);
    }
}

WindowHandle LinuxPlatform::CreateWindow(const WindowDesc& desc) {
    if (!m_display) {
        return nullptr;
    }
    
    std::lock_guard<std::mutex> lock(m_windowsMutex);
    
    auto windowData = std::make_unique<WindowData>();
    windowData->display = m_display;
    windowData->desc = desc;
    windowData->shouldClose = false;
    windowData->context = nullptr;
    
    // Get default screen
    int screen = DefaultScreen(m_display);
    Window root = RootWindow(m_display, screen);
    
    // Create window
    XSetWindowAttributes swa;
    swa.event_mask = ExposureMask | PointerMotionMask | KeyPressMask | KeyReleaseMask |
                     ButtonPressMask | ButtonReleaseMask | StructureNotifyMask;
    
    windowData->window = XCreateWindow(
        m_display, root,
        0, 0, desc.width, desc.height,
        0, CopyFromParent, InputOutput, CopyFromParent,
        CWEventMask, &swa
    );
    
    if (!windowData->window) {
        return nullptr;
    }
    
    // Set window title
    XStoreName(m_display, windowData->window, desc.title.c_str());
    
    // Map window
    XMapWindow(m_display, windowData->window);
    XFlush(m_display);
    
    WindowHandle handle = windowData.get();
    m_windows.push_back(std::move(windowData));
    
    return handle;
}

void LinuxPlatform::DestroyWindow(WindowHandle handle) {
    if (!handle) return;
    
    std::lock_guard<std::mutex> lock(m_windowsMutex);
    auto it = std::find_if(m_windows.begin(), m_windows.end(),
        [handle](const std::unique_ptr<WindowData>& w) {
            return w.get() == handle;
        });
    
    if (it != m_windows.end()) {
        WindowData* window = it->get();
        if (window->context) {
            glXMakeCurrent(window->display, None, nullptr);
            glXDestroyContext(window->display, window->context);
        }
        XDestroyWindow(window->display, window->window);
        m_windows.erase(it);
    }
}

void LinuxPlatform::PollEvents() {
    if (!m_display) {
        return;
    }
    
    XEvent event;
    while (XPending(m_display)) {
        XNextEvent(m_display, &event);
        
        // Find window data
        WindowData* windowData = nullptr;
        {
            std::lock_guard<std::mutex> lock(m_windowsMutex);
            for (auto& w : m_windows) {
                if (w->window == event.xany.window) {
                    windowData = w.get();
                    break;
                }
            }
        }
        
        if (!windowData) {
            continue;
        }
        
        switch (event.type) {
            case ClientMessage:
                // Window close event
                windowData->shouldClose = true;
                break;
            case ConfigureNotify:
                // Window resize
                windowData->desc.width = event.xconfigure.width;
                windowData->desc.height = event.xconfigure.height;
                break;
            // Other events would be handled here
        }
    }
}

bool LinuxPlatform::ShouldClose(WindowHandle handle) {
    if (!handle) {
        return true;
    }
    
    WindowData* window = static_cast<WindowData*>(handle);
    return window->shouldClose;
}

void LinuxPlatform::SwapBuffers(WindowHandle handle) {
    if (!handle) {
        return;
    }
    
    WindowData* window = static_cast<WindowData*>(handle);
    if (window->context) {
        glXSwapBuffers(window->display, window->window);
    }
}

void LinuxPlatform::GetWindowSize(WindowHandle handle, uint32_t& width, uint32_t& height) {
    if (!handle) {
        return;
    }
    
    WindowData* window = static_cast<WindowData*>(handle);
    width = window->desc.width;
    height = window->desc.height;
}

void LinuxPlatform::SetWindowSize(WindowHandle handle, uint32_t width, uint32_t height) {
    if (!handle) {
        return;
    }
    
    WindowData* window = static_cast<WindowData*>(handle);
    XResizeWindow(window->display, window->window, width, height);
    window->desc.width = width;
    window->desc.height = height;
}

std::string LinuxPlatform::GetPersistentDataPath() {
    const char* home = getenv("HOME");
    if (!home) {
        struct passwd* pw = getpwuid(getuid());
        if (pw) {
            home = pw->pw_dir;
        }
    }
    
    if (home) {
        return std::string(home) + "/.local/share/Engine";
    }
    
    return "/tmp/Engine";
}

std::string LinuxPlatform::GetStreamingAssetsPath() {
    return "./Assets";
}

bool LinuxPlatform::FileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

std::vector<uint8_t> LinuxPlatform::ReadFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return {};
    }
    
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::vector<uint8_t> data(size);
    file.read(reinterpret_cast<char*>(data.data()), size);
    return data;
}

bool LinuxPlatform::WriteFile(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    return true;
}

bool LinuxPlatform::CreateDirectory(const std::string& path) {
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
}

bool LinuxPlatform::DeleteFile(const std::string& path) {
    return unlink(path.c_str()) == 0;
}

std::vector<std::string> LinuxPlatform::ListFiles(const std::string& path) {
    std::vector<std::string> files;
    DIR* dir = opendir(path.c_str());
    if (!dir) {
        return files;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_name[0] != '.') {
            files.push_back(entry->d_name);
        }
    }
    
    closedir(dir);
    return files;
}

std::string LinuxPlatform::NormalizePath(const std::string& path) {
    // Simple normalization - resolve . and ..
    std::string result = path;
    std::replace(result.begin(), result.end(), '\\', '/');
    return result;
}

std::string LinuxPlatform::JoinPath(const std::string& a, const std::string& b) {
    if (a.empty()) {
        return b;
    }
    if (b.empty()) {
        return a;
    }
    
    std::string result = a;
    if (result.back() != '/') {
        result += '/';
    }
    result += b;
    return result;
}

std::string LinuxPlatform::GetDirectoryName(const std::string& path) {
    size_t pos = path.find_last_of('/');
    if (pos == std::string::npos) {
        return ".";
    }
    return path.substr(0, pos);
}

std::string LinuxPlatform::GetFileName(const std::string& path) {
    size_t pos = path.find_last_of('/');
    if (pos == std::string::npos) {
        return path;
    }
    return path.substr(pos + 1);
}

std::string LinuxPlatform::GetExtension(const std::string& path) {
    size_t dotPos = path.find_last_of('.');
    size_t slashPos = path.find_last_of('/');
    if (dotPos != std::string::npos && (slashPos == std::string::npos || dotPos > slashPos)) {
        return path.substr(dotPos);
    }
    return "";
}

ThreadHandle LinuxPlatform::CreateThread(ThreadFunc func, void* data) {
    auto threadData = std::make_unique<ThreadData>();
    threadData->func = func;
    threadData->userData = data;
    threadData->thread = std::thread([threadData = threadData.get()]() {
        threadData->func(threadData->userData);
    });
    
    ThreadHandle handle = threadData.get();
    std::lock_guard<std::mutex> lock(m_threadsMutex);
    m_threads.push_back(std::move(threadData));
    return handle;
}

void LinuxPlatform::JoinThread(ThreadHandle handle) {
    if (!handle) {
        return;
    }
    
    ThreadData* threadData = static_cast<ThreadData*>(handle);
    if (threadData->thread.joinable()) {
        threadData->thread.join();
    }
}

void LinuxPlatform::DetachThread(ThreadHandle handle) {
    if (!handle) {
        return;
    }
    
    ThreadData* threadData = static_cast<ThreadData*>(handle);
    if (threadData->thread.joinable()) {
        threadData->thread.detach();
    }
}

void LinuxPlatform::Sleep(uint32_t milliseconds) {
    usleep(milliseconds * 1000);
}

double LinuxPlatform::GetTime() {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    uint64_t ticks = static_cast<uint64_t>(tv.tv_sec) * 1000000ULL + static_cast<uint64_t>(tv.tv_usec);
    return static_cast<double>(ticks - m_startTicks) * m_tickFrequency;
}

uint64_t LinuxPlatform::GetTicks() {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    return static_cast<uint64_t>(tv.tv_sec) * 1000000ULL + static_cast<uint64_t>(tv.tv_usec);
}

double LinuxPlatform::GetTickFrequency() {
    return m_tickFrequency;
}

std::string LinuxPlatform::GetCPUName() {
    std::ifstream file("/proc/cpuinfo");
    if (!file.is_open()) {
        return "Unknown";
    }
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.find("model name") != std::string::npos) {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string name = line.substr(colon + 1);
                // Trim whitespace
                name.erase(0, name.find_first_not_of(" \t"));
                name.erase(name.find_last_not_of(" \t") + 1);
                return name;
            }
        }
    }
    
    return "Unknown";
}

int LinuxPlatform::GetCPUCoreCount() {
    return static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN));
}

size_t LinuxPlatform::GetSystemMemoryMB() {
    std::ifstream file("/proc/meminfo");
    if (!file.is_open()) {
        return 0;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.find("MemTotal") != std::string::npos) {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string value = line.substr(colon + 1);
                // Extract number (in KB)
                size_t kbPos = value.find("kB");
                if (kbPos != std::string::npos) {
                    value = value.substr(0, kbPos);
                    // Trim whitespace
                    value.erase(0, value.find_first_not_of(" \t"));
                    value.erase(value.find_last_not_of(" \t") + 1);
                    try {
                        size_t kb = std::stoull(value);
                        return kb / 1024;  // Convert to MB
                    } catch (...) {
                        return 0;
                    }
                }
            }
        }
    }
    
    return 0;
}

void LinuxPlatform::ShowMessageBox(const std::string& title, const std::string& message) {
    // TODO: Implement using zenity or similar
    Core::Log::InfoFmt("MessageBox [%s]: %s", title.c_str(), message.c_str());
}

} // namespace Engine::Platform
