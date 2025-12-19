#pragma once

#include <string>
#include <functional>
#include <vector>
#include <map>

namespace Engine {
namespace UI {

/**
 * @brief Menu Item Registry
 * 
 * Unity-style menu item registration system
 * Similar to Unity's [MenuItem] attribute
 */
class MenuItemRegistry {
public:
    /**
     * @brief Menu item priority (for ordering)
     */
    enum class Priority {
        Default = 0,
        Low = 100,
        Normal = 50,
        High = 10
    };
    
    /**
     * @brief Register a menu item
     */
    static void RegisterMenuItem(const std::string& menuPath, 
                                std::function<void()> callback,
                                Priority priority = Priority::Default,
                                const std::string& shortcut = "");
    
    /**
     * @brief Unregister a menu item
     */
    static void UnregisterMenuItem(const std::string& menuPath);
    
    /**
     * @brief Execute menu item
     */
    static void ExecuteMenuItem(const std::string& menuPath);
    
    /**
     * @brief Get all registered menu items
     */
    static std::vector<std::string> GetRegisteredMenuItems();
    
    /**
     * @brief Check if menu item is enabled
     */
    static bool IsMenuItemEnabled(const std::string& menuPath);
    
    /**
     * @brief Set menu item enabled state
     */
    static void SetMenuItemEnabled(const std::string& menuPath, bool enabled);
    
    /**
     * @brief Get menu item shortcut
     */
    static std::string GetMenuItemShortcut(const std::string& menuPath);

private:
    struct MenuItem {
        std::string menuPath;
        std::function<void()> callback;
        Priority priority;
        std::string shortcut;
        bool enabled = true;
    };
    
    static std::map<std::string, MenuItem> menuItems_;
};

/**
 * @brief Helper macro for registering menu items
 * Similar to Unity's [MenuItem] attribute
 */
#define REGISTER_MENU_ITEM(path, func, priority, shortcut) \
    namespace { \
        struct MenuItemRegistrar_##func { \
            MenuItemRegistrar_##func() { \
                Engine::UI::MenuItemRegistry::RegisterMenuItem(path, func, priority, shortcut); \
            } \
        }; \
        static MenuItemRegistrar_##func g_menuItemRegistrar_##func; \
    }

} // namespace UI
} // namespace Engine
