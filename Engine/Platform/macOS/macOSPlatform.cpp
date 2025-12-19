#include "macOSPlatform.h"
#include "../../Core/Log.h"
#include <fstream>
#include <algorithm>
#include <cstring>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <mach/mach.h>
#include <mach/mach_time.h>
#include <sys/sysctl.h>

#ifdef __APPLE__
#import <Foundation/Foundation.h>
#import <AppKit/AppKit.h>
#import <Cocoa/Cocoa.h>
#endif

namespace Engine::Platform {

macOSPlatform::macOSPlatform()
    : m_startTicks(0)
    , m_tickFrequency(0.0)
{
#ifdef __APPLE__
    // Initialize Cocoa application
    if (![NSApplication sharedApplication]) {
        [NSApplication sharedApplication];
    }
    
    // Initialize time
    mach_timebase_info_data_t timebase;
    mach_timebase_info(&timebase);
    m_tickFrequency = static_cast<double>(timebase.numer) / static_cast<double>(timebase.denom) / 1e9;
    m_startTicks = mach_absolute_time();
#else
    m_tickFrequency = 1.0 / 1000000.0;
    m_startTicks = 0;
#endif
}

macOSPlatform::~macOSPlatform() {
    std::lock_guard<std::mutex> lock(m_windowsMutex);
    for (auto& window : m_windows) {
        if (window) {
#ifdef __APPLE__
            if (window->context) {
                [window->context release];
            }
            if (window->window) {
                [window->window close];
                [window->window release];
            }
#endif
        }
    }
    m_windows.clear();
}

WindowHandle macOSPlatform::CreateWindow(const WindowDesc& desc) {
#ifdef __APPLE__
    std::lock_guard<std::mutex> lock(m_windowsMutex);
    
    auto windowData = std::make_unique<WindowData>();
    windowData->desc = desc;
    windowData->shouldClose = false;
    
    // Create NSWindow
    NSRect contentRect = NSMakeRect(0, 0, desc.width, desc.height);
    NSWindowStyleMask styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                   NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    
    windowData->window = [[NSWindow alloc]
        initWithContentRect:contentRect
        styleMask:styleMask
        backing:NSBackingStoreBuffered
        defer:NO];
    
    if (!windowData->window) {
        return nullptr;
    }
    
    [windowData->window setTitle:UTF8ToNSString(desc.title)];
    [windowData->window makeKeyAndOrderFront:nil];
    
    // Create OpenGL context
    NSOpenGLPixelFormatAttribute attrs[] = {
        NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersion3_2Core,
        NSOpenGLPFAColorSize, 24,
        NSOpenGLPFAAlphaSize, 8,
        NSOpenGLPFADepthSize, 24,
        NSOpenGLPFADoubleBuffer,
        NSOpenGLPFAAccelerated,
        0
    };
    
    NSOpenGLPixelFormat* pixelFormat = [[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
    windowData->context = [[NSOpenGLContext alloc] initWithFormat:pixelFormat shareContext:nil];
    [pixelFormat release];
    
    if (!windowData->context) {
        [windowData->window release];
        return nullptr;
    }
    
    [windowData->context setView:[windowData->window contentView]];
    [windowData->context makeCurrentContext];
    
    WindowHandle handle = windowData.get();
    m_windows.push_back(std::move(windowData));
    
    return handle;
#else
    return nullptr;
#endif
}

void macOSPlatform::DestroyWindow(WindowHandle handle) {
    if (!handle) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(m_windowsMutex);
    auto it = std::find_if(m_windows.begin(), m_windows.end(),
        [handle](const std::unique_ptr<WindowData>& w) {
            return w.get() == handle;
        });
    
    if (it != m_windows.end()) {
        WindowData* window = it->get();
#ifdef __APPLE__
        if (window->context) {
            [window->context release];
        }
        if (window->window) {
            [window->window close];
            [window->window release];
        }
#endif
        m_windows.erase(it);
    }
}

void macOSPlatform::PollEvents() {
#ifdef __APPLE__
    @autoreleasepool {
        NSEvent* event;
        do {
            event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                        untilDate:[NSDate distantPast]
                                           inMode:NSDefaultRunLoopMode
                                          dequeue:YES];
            if (event) {
                [NSApp sendEvent:event];
                [NSApp updateWindows];
            }
        } while (event);
    }
    
    // Check window close status
    std::lock_guard<std::mutex> lock(m_windowsMutex);
    for (auto& window : m_windows) {
        if (window && window->window) {
            if ([window->window isVisible] == NO) {
                window->shouldClose = true;
            }
        }
    }
#endif
}

bool macOSPlatform::ShouldClose(WindowHandle handle) {
    if (!handle) {
        return true;
    }
    
    WindowData* window = static_cast<WindowData*>(handle);
    return window->shouldClose;
}

void macOSPlatform::SwapBuffers(WindowHandle handle) {
    if (!handle) {
        return;
    }
    
    WindowData* window = static_cast<WindowData*>(handle);
#ifdef __APPLE__
    if (window->context) {
        [window->context flushBuffer];
    }
#endif
}

void macOSPlatform::GetWindowSize(WindowHandle handle, uint32_t& width, uint32_t& height) {
    if (!handle) {
        return;
    }
    
    WindowData* window = static_cast<WindowData*>(handle);
#ifdef __APPLE__
    if (window->window) {
        NSRect frame = [window->window frame];
        width = static_cast<uint32_t>(frame.size.width);
        height = static_cast<uint32_t>(frame.size.height);
    } else {
        width = window->desc.width;
        height = window->desc.height;
    }
#else
    width = window->desc.width;
    height = window->desc.height;
#endif
}

void macOSPlatform::SetWindowSize(WindowHandle handle, uint32_t width, uint32_t height) {
    if (!handle) {
        return;
    }
    
    WindowData* window = static_cast<WindowData*>(handle);
#ifdef __APPLE__
    if (window->window) {
        NSRect frame = [window->window frame];
        frame.size.width = width;
        frame.size.height = height;
        [window->window setFrame:frame display:YES];
    }
#endif
    window->desc.width = width;
    window->desc.height = height;
}

std::string macOSPlatform::GetPersistentDataPath() {
#ifdef __APPLE__
    NSArray* paths = NSSearchPathForDirectoriesInDomains(
        NSApplicationSupportDirectory,
        NSUserDomainMask,
        YES);
    if ([paths count] > 0) {
        NSString* appSupportDir = [paths objectAtIndex:0];
        NSString* engineDir = [appSupportDir stringByAppendingPathComponent:@"Engine"];
        return NSStringToUTF8(engineDir);
    }
#endif
    const char* home = getenv("HOME");
    if (home) {
        return std::string(home) + "/Library/Application Support/Engine";
    }
    return "/tmp/Engine";
}

std::string macOSPlatform::GetStreamingAssetsPath() {
    return "./Assets";
}

bool macOSPlatform::FileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

std::vector<uint8_t> macOSPlatform::ReadFile(const std::string& path) {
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

bool macOSPlatform::WriteFile(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    return true;
}

bool macOSPlatform::CreateDirectory(const std::string& path) {
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
}

bool macOSPlatform::DeleteFile(const std::string& path) {
    return unlink(path.c_str()) == 0;
}

std::vector<std::string> macOSPlatform::ListFiles(const std::string& path) {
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

std::string macOSPlatform::NormalizePath(const std::string& path) {
    std::string result = path;
    std::replace(result.begin(), result.end(), '\\', '/');
    return result;
}

std::string macOSPlatform::JoinPath(const std::string& a, const std::string& b) {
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

std::string macOSPlatform::GetDirectoryName(const std::string& path) {
    size_t pos = path.find_last_of('/');
    if (pos == std::string::npos) {
        return ".";
    }
    return path.substr(0, pos);
}

std::string macOSPlatform::GetFileName(const std::string& path) {
    size_t pos = path.find_last_of('/');
    if (pos == std::string::npos) {
        return path;
    }
    return path.substr(pos + 1);
}

std::string macOSPlatform::GetExtension(const std::string& path) {
    size_t dotPos = path.find_last_of('.');
    size_t slashPos = path.find_last_of('/');
    if (dotPos != std::string::npos && (slashPos == std::string::npos || dotPos > slashPos)) {
        return path.substr(dotPos);
    }
    return "";
}

ThreadHandle macOSPlatform::CreateThread(ThreadFunc func, void* data) {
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

void macOSPlatform::JoinThread(ThreadHandle handle) {
    if (!handle) {
        return;
    }
    
    ThreadData* threadData = static_cast<ThreadData*>(handle);
    if (threadData->thread.joinable()) {
        threadData->thread.join();
    }
}

void macOSPlatform::DetachThread(ThreadHandle handle) {
    if (!handle) {
        return;
    }
    
    ThreadData* threadData = static_cast<ThreadData*>(handle);
    if (threadData->thread.joinable()) {
        threadData->thread.detach();
    }
}

void macOSPlatform::Sleep(uint32_t milliseconds) {
    usleep(milliseconds * 1000);
}

double macOSPlatform::GetTime() {
#ifdef __APPLE__
    uint64_t ticks = mach_absolute_time();
    return static_cast<double>(ticks - m_startTicks) * m_tickFrequency;
#else
    return 0.0;
#endif
}

uint64_t macOSPlatform::GetTicks() {
#ifdef __APPLE__
    return mach_absolute_time();
#else
    return 0;
#endif
}

double macOSPlatform::GetTickFrequency() {
    return m_tickFrequency;
}

std::string macOSPlatform::GetCPUName() {
#ifdef __APPLE__
    size_t size = 0;
    sysctlbyname("machdep.cpu.brand_string", nullptr, &size, nullptr, 0);
    if (size > 0) {
        std::vector<char> buffer(size);
        sysctlbyname("machdep.cpu.brand_string", buffer.data(), &size, nullptr, 0);
        return std::string(buffer.data());
    }
#endif
    return "Unknown";
}

int macOSPlatform::GetCPUCoreCount() {
#ifdef __APPLE__
    int cores = 0;
    size_t size = sizeof(cores);
    sysctlbyname("hw.ncpu", &cores, &size, nullptr, 0);
    return cores;
#else
    return sysconf(_SC_NPROCESSORS_ONLN);
#endif
}

size_t macOSPlatform::GetSystemMemoryMB() {
#ifdef __APPLE__
    int64_t mem = 0;
    size_t size = sizeof(mem);
    sysctlbyname("hw.memsize", &mem, &size, nullptr, 0);
    return static_cast<size_t>(mem / (1024 * 1024));
#else
    return 0;
#endif
}

void macOSPlatform::ShowMessageBox(const std::string& title, const std::string& message) {
#ifdef __APPLE__
    @autoreleasepool {
        NSAlert* alert = [[NSAlert alloc] init];
        [alert setMessageText:UTF8ToNSString(title)];
        [alert setInformativeText:UTF8ToNSString(message)];
        [alert setAlertStyle:NSInformationalAlertStyle];
        [alert runModal];
        [alert release];
    }
#else
    Core::Log::InfoFmt("MessageBox [%s]: %s", title.c_str(), message.c_str());
#endif
}

std::string macOSPlatform::NSStringToUTF8(NSString* nsString) {
#ifdef __APPLE__
    if (!nsString) {
        return "";
    }
    const char* utf8 = [nsString UTF8String];
    return utf8 ? std::string(utf8) : "";
#else
    return "";
#endif
}

NSString* macOSPlatform::UTF8ToNSString(const std::string& utf8) {
#ifdef __APPLE__
    return [NSString stringWithUTF8String:utf8.c_str()];
#else
    return nullptr;
#endif
}

} // namespace Engine::Platform
