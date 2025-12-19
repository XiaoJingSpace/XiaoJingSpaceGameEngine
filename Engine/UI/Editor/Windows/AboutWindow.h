#pragma once

#include "../EditorWindow.h"

namespace Engine {
namespace UI {

/**
 * @brief About Window
 * 
 * Displays engine information and version
 */
class AboutWindow : public EditorWindow {
public:
    AboutWindow();
    ~AboutWindow() override = default;

protected:
    void OnGUI() override;
    void OnEnable() override;
};

} // namespace UI
} // namespace Engine
