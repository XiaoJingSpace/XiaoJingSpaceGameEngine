#pragma once

#include "../UI/Editor/ConsolePanel.h"
#include <string>
#include <memory>

namespace Engine {
namespace Core {

/**
 * @brief Logging system
 * 
 * Provides logging functionality that integrates with ConsolePanel
 */
class Log {
public:
    /**
     * @brief Initialize logging system
     */
    static void Initialize(UI::ConsolePanel* consolePanel);

    /**
     * @brief Shutdown logging system
     */
    static void Shutdown();

    /**
     * @brief Log info message
     */
    static void Info(const ::std::string& message);

    /**
     * @brief Log warning message
     */
    static void Warning(const ::std::string& message);

    /**
     * @brief Log error message
     */
    static void Error(const ::std::string& message);

    /**
     * @brief Log formatted message
     */
    template<typename... Args>
    static void InfoFmt(const ::std::string& format, Args... args);

    template<typename... Args>
    static void WarningFmt(const ::std::string& format, Args... args);

    template<typename... Args>
    static void ErrorFmt(const ::std::string& format, Args... args);

private:
    static UI::ConsolePanel* s_consolePanel;
};

// Template implementations
template<typename... Args>
void Log::InfoFmt(const ::std::string& format, Args... args) {
    if (s_consolePanel) {
        char buffer[1024];
        snprintf(buffer, sizeof(buffer), format.c_str(), args...);
        s_consolePanel->AddLog(UI::ConsolePanel::LogType::Info, buffer);
    }
}

template<typename... Args>
void Log::WarningFmt(const ::std::string& format, Args... args) {
    if (s_consolePanel) {
        char buffer[1024];
        snprintf(buffer, sizeof(buffer), format.c_str(), args...);
        s_consolePanel->AddLog(UI::ConsolePanel::LogType::Warning, buffer);
    }
}

template<typename... Args>
void Log::ErrorFmt(const ::std::string& format, Args... args) {
    if (s_consolePanel) {
        char buffer[1024];
        snprintf(buffer, sizeof(buffer), format.c_str(), args...);
        s_consolePanel->AddLog(UI::ConsolePanel::LogType::Error, buffer);
    }
}

} // namespace Core
} // namespace Engine
