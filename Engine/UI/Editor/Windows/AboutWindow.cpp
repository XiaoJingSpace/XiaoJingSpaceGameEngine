#include "AboutWindow.h"
#include "../../../Core/Log.h"
#include "../../../Application/Application.h"
#include <imgui.h>
#include <string>
#include <sstream>
#include <iomanip>

namespace Engine {
namespace UI {

AboutWindow::AboutWindow() {
    SetTitle("About");
    SetSize(400, 300);
}

void AboutWindow::OnEnable() {
    // Window opened
}

void AboutWindow::OnGUI() {
    // Logo/Title
    ImGui::SetWindowFontScale(1.5f);
    ImGui::Text("XiaoJing Space Game Engine");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::Separator();
    
    // Version info
    ImGui::Text("Version: 1.0.0");
    ImGui::Text("Build Date: %s %s", __DATE__, __TIME__);
    
    // Get compiler info
    #ifdef _MSC_VER
        ImGui::Text("Compiler: MSVC %d", _MSC_VER);
    #elif defined(__GNUC__)
        ImGui::Text("Compiler: GCC %d.%d.%d", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
    #elif defined(__clang__)
        ImGui::Text("Compiler: Clang %d.%d.%d", __clang_major__, __clang_minor__, __clang_patchlevel__);
    #endif
    
    ImGui::Separator();
    
    // Description
    ImGui::TextWrapped("A Unity-style game engine with double-precision coordinate system for large space games.");
    
    ImGui::Separator();
    
    // Built with
    ImGui::Text("Built with:");
    ImGui::BulletText("C++17");
    ImGui::BulletText("ImGui (Dear ImGui)");
    ImGui::BulletText("OpenGL / DirectX / Vulkan");
    ImGui::BulletText("Bullet Physics");
    ImGui::BulletText("stb_image");
    
    ImGui::Separator();
    
    // Links
    ImGui::Text("Links:");
    if (ImGui::Button("GitHub Repository")) {
        #ifdef _WIN32
            system("start https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine");
        #elif __APPLE__
            system("open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine");
        #else
            system("xdg-open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine");
        #endif
    }
    ImGui::SameLine();
    if (ImGui::Button("Documentation")) {
        #ifdef _WIN32
            system("start https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki");
        #elif __APPLE__
            system("open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki");
        #else
            system("xdg-open https://github.com/XiaoJingSpace/XiaoJingSpaceGameEngine/wiki");
        #endif
    }
    
    ImGui::Separator();
    
    // Copyright
    ImGui::Text("Copyright (c) 2024 XiaoJing Space");
    ImGui::Text("All rights reserved.");
    
    ImGui::Separator();
    
    // Close button
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - 100) * 0.5f);
    if (ImGui::Button("Close", ImVec2(100, 0))) {
        Close();
    }
}

} // namespace UI
} // namespace Engine
