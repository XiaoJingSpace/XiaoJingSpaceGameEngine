#include "MenuItemRegistry.h"
#include <algorithm>

namespace Engine {
namespace UI {

std::map<std::string, MenuItemRegistry::MenuItem> MenuItemRegistry::menuItems_;

void MenuItemRegistry::RegisterMenuItem(const std::string& menuPath,
                                       std::function<void()> callback,
                                       Priority priority,
                                       const std::string& shortcut) {
    MenuItem item;
    item.menuPath = menuPath;
    item.callback = callback;
    item.priority = priority;
    item.shortcut = shortcut;
    item.enabled = true;
    
    menuItems_[menuPath] = item;
}

void MenuItemRegistry::UnregisterMenuItem(const std::string& menuPath) {
    menuItems_.erase(menuPath);
}

void MenuItemRegistry::ExecuteMenuItem(const std::string& menuPath) {
    auto it = menuItems_.find(menuPath);
    if (it != menuItems_.end() && it->second.enabled && it->second.callback) {
        it->second.callback();
    }
}

std::vector<std::string> MenuItemRegistry::GetRegisteredMenuItems() {
    std::vector<std::string> items;
    items.reserve(menuItems_.size());
    
    for (const auto& pair : menuItems_) {
        items.push_back(pair.first);
    }
    
    // Sort by priority
    std::sort(items.begin(), items.end(), [](const std::string& a, const std::string& b) {
        auto itA = menuItems_.find(a);
        auto itB = menuItems_.find(b);
        if (itA != menuItems_.end() && itB != menuItems_.end()) {
            return static_cast<int>(itA->second.priority) < static_cast<int>(itB->second.priority);
        }
        return a < b;
    });
    
    return items;
}

bool MenuItemRegistry::IsMenuItemEnabled(const std::string& menuPath) {
    auto it = menuItems_.find(menuPath);
    if (it != menuItems_.end()) {
        return it->second.enabled;
    }
    return false;
}

void MenuItemRegistry::SetMenuItemEnabled(const std::string& menuPath, bool enabled) {
    auto it = menuItems_.find(menuPath);
    if (it != menuItems_.end()) {
        it->second.enabled = enabled;
    }
}

std::string MenuItemRegistry::GetMenuItemShortcut(const std::string& menuPath) {
    auto it = menuItems_.find(menuPath);
    if (it != menuItems_.end()) {
        return it->second.shortcut;
    }
    return "";
}

} // namespace UI
} // namespace Engine
