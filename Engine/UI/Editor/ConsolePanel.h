#pragma once

// CRITICAL: Include standard library headers BEFORE Engine namespace
// This prevents MSVC from incorrectly resolving std as Engine::std
#include <string>
#include <vector>
#include <mutex>
#include <chrono>
#include <ctime>
#include <cstring>

namespace Engine {
namespace UI {

/**
 * @brief Console Panel
 * 
 * Displays log messages (Info, Warning, Error) similar to Unity Console.
 * Supports filtering, clearing, and collapsing duplicate messages.
 */
class ConsolePanel {
public:
    /**
     * @brief Log message types
     */
    enum class LogType {
        Info,
        Warning,
        Error
    };
    
    /**
     * @brief Log message entry
     */
    struct LogEntry {
        LogType type;
        std::string message;
        std::string timestamp;
        std::string stackTrace;  // Error stack trace (for errors)
        std::vector<std::string> stackFrames;  // Parsed stack trace frames
        int count = 1; // For collapsed mode
        bool stackExpanded = false;  // Whether stack trace is expanded
        std::chrono::system_clock::time_point timePoint;  // Full timestamp
        
        LogEntry(LogType t, const std::string& msg, const std::string& stack = "")
            : type(t), message(msg), stackTrace(stack) {
            timePoint = std::chrono::system_clock::now();
            auto time = std::chrono::system_clock::to_time_t(timePoint);
            char buffer[64];
            struct tm timeInfo;
            localtime_s(&timeInfo, &time);
            strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeInfo);
            timestamp = buffer;
            
            // Parse stack trace into frames
            if (!stackTrace.empty()) {
                ParseStackTrace(stackTrace);
            }
        }
        
    private:
        void ParseStackTrace(const std::string& stack);
    };
    
    ConsolePanel();
    ~ConsolePanel() = default;
    
    /**
     * @brief Render the Console panel
     */
    void Render();
    
    /**
     * @brief Add a log message
     */
    void AddLog(LogType type, const std::string& message, const std::string& stackTrace = "");
    
    /**
     * @brief Clear all logs
     */
    void Clear();
    
    /**
     * @brief Export logs to file
     */
    bool ExportLogs(const std::string& filePath, const std::string& format = "txt") const;
    
    /**
     * @brief Export logs with filter (by type, time range)
     */
    bool ExportLogsFiltered(const std::string& filePath, const std::string& format = "txt",
                           LogType filterType = LogType::Info, 
                           const std::chrono::system_clock::time_point& startTime = {},
                           const std::chrono::system_clock::time_point& endTime = {}) const;
    
    /**
     * @brief Get log statistics
     */
    void GetLogStatistics(int& infoCount, int& warningCount, int& errorCount) const;
    
    /**
     * @brief Set panel title
     */
    void SetTitle(const std::string& title) { title_ = title; }
    
    /**
     * @brief Get panel title
     */
    const std::string& GetTitle() const { return title_; }
    
private:
    std::string title_ = "Console";
    
    std::vector<LogEntry> logs_;
    std::mutex logsMutex_;
    
    // Filter options
    bool showInfo_ = true;
    bool showWarning_ = true;
    bool showError_ = true;
    
    // Display options
    bool collapse_ = false; // Collapse duplicate messages
    bool clearOnPlay_ = false; // Clear logs when play starts
    
    /**
     * @brief Check if should clear on play
     */
    bool ShouldClearOnPlay() const { return clearOnPlay_; }
    
    // UI state
    bool autoScroll_ = true;
    char searchFilter_[256] = {0};
    bool useRegex_ = false;  // Use regex for search
    std::chrono::system_clock::time_point filterStartTime_;
    std::chrono::system_clock::time_point filterEndTime_;
    bool useTimeFilter_ = false;
    
    /**
     * @brief Render log entry
     */
    void RenderLogEntry(const LogEntry& entry, int index);
    
    /**
     * @brief Render stack trace
     */
    void RenderStackTrace(const LogEntry& entry);
    
    /**
     * @brief Check if log entry matches filter
     */
    bool MatchesFilter(const LogEntry& entry) const;
    
    /**
     * @brief Check if log entry matches time filter
     */
    bool MatchesTimeFilter(const LogEntry& entry) const;
    
    /**
     * @brief Parse stack frame to extract file path and line number
     */
    void ParseStackFrame(const std::string& frame, std::string& filePath, int& lineNumber);
    
    /**
     * @brief Navigate to code file at specified line
     */
    void NavigateToCode(const std::string& filePath, int lineNumber);
    
    /**
     * @brief Parse time string to time_point
     */
    void ParseTimeString(const char* timeStr, std::chrono::system_clock::time_point& timePoint);
    
    /**
     * @brief Get log type icon/color
     */
    const char* GetLogTypeIcon(LogType type) const;
    
    /**
     * @brief Get log type color
     */
    void GetLogTypeColor(LogType type, float* r, float* g, float* b) const;
    
    /**
     * @brief Render export dialog
     */
    void RenderExportDialog();
    
    /**
     * @brief Export logs to TXT format
     */
    bool ExportToTXT(const std::string& filePath, const std::vector<LogEntry>& logsToExport) const;
    
    /**
     * @brief Export logs to CSV format
     */
    bool ExportToCSV(const std::string& filePath, const std::vector<LogEntry>& logsToExport) const;
    
    /**
     * @brief Export logs to HTML format
     */
    bool ExportToHTML(const std::string& filePath, const std::vector<LogEntry>& logsToExport) const;
    
    // Export dialog state
    bool showExportDialog_ = false;
    char exportPath_[512] = {0};
    int exportFormat_ = 0;  // 0=TXT, 1=CSV, 2=HTML
    bool exportFiltered_ = false;
};

} // namespace UI
} // namespace Engine
