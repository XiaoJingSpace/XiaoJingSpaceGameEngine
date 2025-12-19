#include "EditorWindow.h"
#include "EditorPrefs.h"
#include <imgui.h>
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <sstream>

namespace Engine {
namespace UI {

EditorWindow::EditorWindow() 
    : title_("Editor Window"), isOpen_(false), windowFlags_(0) {
}

EditorWindow::~EditorWindow() {
    OnDestroy();
}

void EditorWindow::Open() {
    if (!isOpen_) {
        isOpen_ = true;
        LoadWindowState(); // Load saved window state
        OnEnable();
    }
}

void EditorWindow::Close() {
    if (isOpen_) {
        SaveWindowState(); // Save window state before closing
        isOpen_ = false;
        OnDisable();
    }
}

void EditorWindow::Focus() {
    if (isOpen_) {
        ImGui::SetWindowFocus(title_.c_str());
    }
}

void EditorWindow::Render() {
    if (!isOpen_) {
        return;
    }
    
    // Set initial size and position if needed
    if (sizeSet_) {
        ImGui::SetNextWindowSize(ImVec2(initialWidth_, initialHeight_), ImGuiCond_FirstUseEver);
    }
    if (positionSet_) {
        ImGui::SetNextWindowPos(ImVec2(initialX_, initialY_), ImGuiCond_FirstUseEver);
    }
    
    // Begin window
    bool wasOpen = wasOpen_;
    wasOpen_ = ImGui::Begin(title_.c_str(), &isOpen_, windowFlags_);
    
    // Handle window open/close
    if (!wasOpen && wasOpen_) {
        OnEnable();
    } else if (wasOpen && !wasOpen_) {
        SaveWindowState(); // Save state when window is being closed
        OnDisable();
        isOpen_ = false;
    }
    
    // Handle focus
    bool isFocused = ImGui::IsWindowFocused();
    if (!wasFocused_ && isFocused) {
        OnFocus();
    } else if (wasFocused_ && !isFocused) {
        OnLostFocus();
    }
    wasFocused_ = isFocused;
    
    // Render window content
    if (wasOpen_) {
        OnGUI();
    }
    
    ImGui::End();
}

void EditorWindow::GetSize(float& width, float& height) const {
    if (wasOpen_) {
        ImVec2 size = ImGui::GetWindowSize();
        width = size.x;
        height = size.y;
    } else {
        width = initialWidth_;
        height = initialHeight_;
    }
}

void EditorWindow::SetSize(float width, float height) {
    initialWidth_ = width;
    initialHeight_ = height;
    sizeSet_ = true;
    if (wasOpen_) {
        ImGui::SetWindowSize(ImVec2(width, height));
    }
}

void EditorWindow::GetPosition(float& x, float& y) const {
    if (wasOpen_) {
        ImVec2 pos = ImGui::GetWindowPos();
        x = pos.x;
        y = pos.y;
    } else {
        x = initialX_;
        y = initialY_;
    }
}

void EditorWindow::SetPosition(float x, float y) {
    initialX_ = x;
    initialY_ = y;
    positionSet_ = true;
    if (wasOpen_) {
        ImGui::SetWindowPos(ImVec2(x, y));
    }
}

bool EditorWindow::IsFocused() const {
    return wasOpen_ && ImGui::IsWindowFocused();
}

bool EditorWindow::IsDocked() const {
    return wasOpen_ && ImGui::IsWindowDocked();
}

void EditorWindow::SaveWindowState() {
    if (!wasOpen_) {
        return;
    }
    
    // Generate preference key prefix
    std::string keyPrefix = "WindowState." + title_ + ".";
    
    // Save position
    ImVec2 pos = ImGui::GetWindowPos();
    EditorPrefs::SetFloat(keyPrefix + "PosX", pos.x);
    EditorPrefs::SetFloat(keyPrefix + "PosY", pos.y);
    
    // Save size
    ImVec2 size = ImGui::GetWindowSize();
    EditorPrefs::SetFloat(keyPrefix + "Width", size.x);
    EditorPrefs::SetFloat(keyPrefix + "Height", size.y);
    
    // Save dock state
    bool isDocked = ImGui::IsWindowDocked();
    EditorPrefs::SetBool(keyPrefix + "Docked", isDocked);
    
    // Save collapsed state
    bool isCollapsed = ImGui::IsWindowCollapsed();
    EditorPrefs::SetBool(keyPrefix + "Collapsed", isCollapsed);
}

void EditorWindow::LoadWindowState() {
    // Generate preference key prefix
    std::string keyPrefix = "WindowState." + title_ + ".";
    
    // Load position
    float posX = EditorPrefs::GetFloat(keyPrefix + "PosX", initialX_);
    float posY = EditorPrefs::GetFloat(keyPrefix + "PosY", initialY_);
    
    // Load size
    float width = EditorPrefs::GetFloat(keyPrefix + "Width", initialWidth_);
    float height = EditorPrefs::GetFloat(keyPrefix + "Height", initialHeight_);
    
    // Load dock state
    bool wasDocked = EditorPrefs::GetBool(keyPrefix + "Docked", false);
    
    // Load collapsed state
    bool wasCollapsed = EditorPrefs::GetBool(keyPrefix + "Collapsed", false);
    
    // Apply loaded state
    if (posX != initialX_ || posY != initialY_) {
        SetPosition(posX, posY);
    }
    
    if (width != initialWidth_ || height != initialHeight_) {
        SetSize(width, height);
    }
    
    // Note: Dock state and collapsed state are handled by ImGui automatically
    // when window is created, but we can set them if needed
    if (wasCollapsed) {
        // ImGui handles collapsed state through window flags or state
        // This is set when window is rendered
    }
}

// EditorWindowManager implementation
EditorWindowManager& EditorWindowManager::GetInstance() {
    static EditorWindowManager instance;
    return instance;
}

void EditorWindowManager::RegisterWindow(const std::string& menuPath, const std::string& windowTitle,
                                        std::function<std::unique_ptr<EditorWindow>()> createFunc) {
    WindowRegistration reg;
    reg.menuPath = menuPath;
    reg.windowTitle = windowTitle;
    reg.createFunc = createFunc;
    registeredWindows_[menuPath] = reg;
}

void EditorWindowManager::OpenWindow(const std::string& menuPath) {
    auto it = registeredWindows_.find(menuPath);
    if (it == registeredWindows_.end()) {
        return;
    }
    
    // Check if window is already open
    for (const auto& window : openWindows_) {
        if (window->GetTitle() == it->second.windowTitle && window->IsOpen()) {
            window->Focus();
            return;
        }
    }
    
    // Create and open new window
    auto window = it->second.createFunc();
    if (window) {
        window->Open();
        openWindows_.push_back(std::move(window));
    }
}

void EditorWindowManager::CloseWindow(EditorWindow* window) {
    if (window) {
        window->Close();
    }
    RemoveClosedWindows();
}

void EditorWindowManager::CloseAllWindows() {
    for (auto& window : openWindows_) {
        window->Close();
    }
    RemoveClosedWindows();
}

void EditorWindowManager::RenderWindows() {
    RemoveClosedWindows();
    
    for (auto& window : openWindows_) {
        if (window && window->IsOpen()) {
            window->Render();
        }
    }
    
    RemoveClosedWindows();
}

std::vector<std::string> EditorWindowManager::GetRegisteredMenuPaths() const {
    std::vector<std::string> paths;
    paths.reserve(registeredWindows_.size());
    
    for (const auto& pair : registeredWindows_) {
        paths.push_back(pair.first);
    }
    
    return paths;
}

bool EditorWindowManager::IsWindowOpen(const std::string& menuPath) const {
    auto it = registeredWindows_.find(menuPath);
    if (it == registeredWindows_.end()) {
        return false;
    }
    
    for (const auto& window : openWindows_) {
        if (window->GetTitle() == it->second.windowTitle && window->IsOpen()) {
            return true;
        }
    }
    
    return false;
}

EditorWindow* EditorWindowManager::GetWindow(const std::string& menuPath) const {
    auto it = registeredWindows_.find(menuPath);
    if (it == registeredWindows_.end()) {
        return nullptr;
    }
    
    for (const auto& window : openWindows_) {
        if (window->GetTitle() == it->second.windowTitle && window->IsOpen()) {
            return window.get();
        }
    }
    
    return nullptr;
}

void EditorWindowManager::RemoveClosedWindows() {
    openWindows_.erase(
        std::remove_if(openWindows_.begin(), openWindows_.end(),
            [](const std::unique_ptr<EditorWindow>& window) {
                return !window || !window->IsOpen();
            }),
        openWindows_.end()
    );
}

} // namespace UI
} // namespace Engine
