#pragma once

#include <string>
#include <memory>
#include <functional>
#include <vector>
#include <unordered_map>

// Forward declaration
struct ImGuiContext;

namespace Engine {
namespace UI {

/**
 * @brief Editor Window base class
 * 
 * Base class for all custom editor windows (similar to Unity's EditorWindow)
 */
class EditorWindow {
public:
    EditorWindow();
    virtual ~EditorWindow();
    
    /**
     * @brief Get window title
     */
    const std::string& GetTitle() const { return title_; }
    
    /**
     * @brief Set window title
     */
    void SetTitle(const std::string& title) { title_ = title; }
    
    /**
     * @brief Check if window is open
     */
    bool IsOpen() const { return isOpen_; }
    
    /**
     * @brief Open the window
     */
    void Open();
    
    /**
     * @brief Close the window
     */
    void Close();
    
    /**
     * @brief Focus the window
     */
    void Focus();
    
    /**
     * @brief Render the window
     * Called every frame by EditorWindowManager
     */
    void Render();
    
    /**
     * @brief Get window flags
     */
    int GetWindowFlags() const { return windowFlags_; }
    
    /**
     * @brief Set window flags
     */
    void SetWindowFlags(int flags) { windowFlags_ = flags; }
    
    /**
     * @brief Get window size
     */
    void GetSize(float& width, float& height) const;
    
    /**
     * @brief Set window size
     */
    void SetSize(float width, float height);
    
    /**
     * @brief Get window position
     */
    void GetPosition(float& x, float& y) const;
    
    /**
     * @brief Set window position
     */
    void SetPosition(float x, float y);
    
    /**
     * @brief Check if window is focused
     */
    bool IsFocused() const;
    
    /**
     * @brief Check if window is docked
     */
    bool IsDocked() const;
    
    /**
     * @brief Save window state (position, size, dock state)
     */
    void SaveWindowState();
    
    /**
     * @brief Load window state (position, size, dock state)
     */
    void LoadWindowState();

protected:
    /**
     * @brief OnGUI - Override this to implement window content
     */
    virtual void OnGUI() = 0;
    
    /**
     * @brief Called when window is opened
     */
    virtual void OnEnable() {}
    
    /**
     * @brief Called when window is closed
     */
    virtual void OnDisable() {}
    
    /**
     * @brief Called when window gains focus
     */
    virtual void OnFocus() {}
    
    /**
     * @brief Called when window loses focus
     */
    virtual void OnLostFocus() {}
    
    /**
     * @brief Called when window is destroyed
     */
    virtual void OnDestroy() {}

private:
    std::string title_;
    bool isOpen_ = false;
    bool wasOpen_ = false;
    bool wasFocused_ = false;
    int windowFlags_ = 0;
    float initialWidth_ = 400.0f;
    float initialHeight_ = 300.0f;
    float initialX_ = 100.0f;
    float initialY_ = 100.0f;
    bool sizeSet_ = false;
    bool positionSet_ = false;
    
    friend class EditorWindowManager;
};

/**
 * @brief Editor Window Manager
 * 
 * Manages all editor windows (similar to Unity's EditorWindow management)
 */
class EditorWindowManager {
public:
    static EditorWindowManager& GetInstance();
    
    /**
     * @brief Register a window type
     */
    template<typename T>
    void RegisterWindow(const std::string& menuPath, const std::string& windowTitle);
    
    /**
     * @brief Register a window with custom creation function
     */
    void RegisterWindow(const std::string& menuPath, const std::string& windowTitle,
                       std::function<std::unique_ptr<EditorWindow>()> createFunc);
    
    /**
     * @brief Open a window by menu path
     */
    void OpenWindow(const std::string& menuPath);
    
    /**
     * @brief Close a window
     */
    void CloseWindow(EditorWindow* window);
    
    /**
     * @brief Close all windows
     */
    void CloseAllWindows();
    
    /**
     * @brief Render all open windows
     */
    void RenderWindows();
    
    /**
     * @brief Get all registered window menu paths
     */
    std::vector<std::string> GetRegisteredMenuPaths() const;
    
    /**
     * @brief Check if a window is open
     */
    bool IsWindowOpen(const std::string& menuPath) const;
    
    /**
     * @brief Get window by menu path
     */
    EditorWindow* GetWindow(const std::string& menuPath) const;

private:
    EditorWindowManager() = default;
    ~EditorWindowManager() = default;
    EditorWindowManager(const EditorWindowManager&) = delete;
    EditorWindowManager& operator=(const EditorWindowManager&) = delete;
    
    struct WindowRegistration {
        std::string menuPath;
        std::string windowTitle;
        std::function<std::unique_ptr<EditorWindow>()> createFunc;
    };
    
    std::unordered_map<std::string, WindowRegistration> registeredWindows_;
    std::vector<std::unique_ptr<EditorWindow>> openWindows_;
    
    void RemoveClosedWindows();
};

// Template implementation
template<typename T>
void EditorWindowManager::RegisterWindow(const std::string& menuPath, const std::string& windowTitle) {
    RegisterWindow(menuPath, windowTitle, [windowTitle]() {
        auto window = std::make_unique<T>();
        window->SetTitle(windowTitle);
        return window;
    });
}

} // namespace UI
} // namespace Engine
