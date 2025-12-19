#include "Log.h"

namespace Engine {
namespace Core {

UI::ConsolePanel* Log::s_consolePanel = nullptr;

void Log::Initialize(UI::ConsolePanel* consolePanel) {
    s_consolePanel = consolePanel;
}

void Log::Shutdown() {
    s_consolePanel = nullptr;
}

void Log::Info(const ::std::string& message) {
    if (s_consolePanel) {
        s_consolePanel->AddLog(UI::ConsolePanel::LogType::Info, message);
    }
}

void Log::Warning(const ::std::string& message) {
    if (s_consolePanel) {
        s_consolePanel->AddLog(UI::ConsolePanel::LogType::Warning, message);
    }
}

void Log::Error(const ::std::string& message) {
    if (s_consolePanel) {
        s_consolePanel->AddLog(UI::ConsolePanel::LogType::Error, message);
    }
}

} // namespace Core
} // namespace Engine
