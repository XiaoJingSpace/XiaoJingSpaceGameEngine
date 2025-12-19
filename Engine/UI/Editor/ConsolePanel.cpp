#include "ConsolePanel.h"
#include "../../Platform/PlatformManager.h"
#include "../../Core/Log.h"
#include <imgui.h>
#include <algorithm>
#include <cstring>
#include <cctype>
#include <fstream>
#include <sstream>
#include <regex>
#include <iomanip>

namespace Engine {
namespace UI {

ConsolePanel::ConsolePanel() {
    memset(searchFilter_, 0, sizeof(searchFilter_));
}

void ConsolePanel::Render() {
    ImGui::Begin(title_.c_str());
    
    // Toolbar
    if (ImGui::Button("Clear")) {
        Clear();
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Export")) {
        showExportDialog_ = true;
    }
    ImGui::SameLine();
    
    ImGui::Checkbox("Collapse", &collapse_);
    ImGui::SameLine();
    
    ImGui::Checkbox("Clear on Play", &clearOnPlay_);
    ImGui::SameLine();
    
    ImGui::Checkbox("Auto Scroll", &autoScroll_);
    ImGui::SameLine();
    
    // Log statistics
    int infoCount, warningCount, errorCount;
    GetLogStatistics(infoCount, warningCount, errorCount);
    ImGui::Text("Info: %d | Warning: %d | Error: %d", infoCount, warningCount, errorCount);
    ImGui::SameLine();
    
    // Filter buttons
    ImGui::PushStyleColor(ImGuiCol_Button, showInfo_ ? ImVec4(0.2f, 0.7f, 0.2f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    if (ImGui::Button("Info")) {
        showInfo_ = !showInfo_;
    }
    ImGui::PopStyleColor();
    ImGui::SameLine();
    
    ImGui::PushStyleColor(ImGuiCol_Button, showWarning_ ? ImVec4(0.9f, 0.7f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    if (ImGui::Button("Warning")) {
        showWarning_ = !showWarning_;
    }
    ImGui::PopStyleColor();
    ImGui::SameLine();
    
    ImGui::PushStyleColor(ImGuiCol_Button, showError_ ? ImVec4(0.9f, 0.2f, 0.2f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    if (ImGui::Button("Error")) {
        showError_ = !showError_;
    }
    ImGui::PopStyleColor();
    
    ImGui::Separator();
    
    // Search filter with regex option
    ImGui::PushItemWidth(-1);
    if (ImGui::InputText("##Search", searchFilter_, sizeof(searchFilter_))) {
        // Filter changed
    }
    ImGui::PopItemWidth();
    ImGui::SameLine();
    ImGui::Checkbox("Regex", &useRegex_);
    
    // Time filter
    ImGui::Checkbox("Time Filter", &useTimeFilter_);
    if (useTimeFilter_) {
        ImGui::SameLine();
        
        // Time range inputs
        static char startTimeStr[32] = "00:00:00";
        static char endTimeStr[32] = "23:59:59";
        
        ImGui::PushItemWidth(80);
        if (ImGui::InputText("From", startTimeStr, sizeof(startTimeStr))) {
            // Parse start time
            ParseTimeString(startTimeStr, filterStartTime_);
        }
        ImGui::PopItemWidth();
        ImGui::SameLine();
        
        ImGui::PushItemWidth(80);
        if (ImGui::InputText("To", endTimeStr, sizeof(endTimeStr))) {
            // Parse end time
            ParseTimeString(endTimeStr, filterEndTime_);
        }
        ImGui::PopItemWidth();
    }
    
    ImGui::Separator();
    
    // Log list
    ImGui::BeginChild("LogList", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
    
    std::lock_guard<std::mutex> lock(logsMutex_);
    
    int visibleCount = 0;
    for (size_t i = 0; i < logs_.size(); ++i) {
        const auto& entry = logs_[i];
        
        if (!MatchesFilter(entry)) {
            continue;
        }
        
        RenderLogEntry(entry, static_cast<int>(i));
        visibleCount++;
    }
    
    // Auto scroll to bottom
    if (autoScroll_ && visibleCount > 0) {
        ImGui::SetScrollHereY(1.0f);
    }
    
    ImGui::EndChild();
    
    // Export dialog
    if (showExportDialog_) {
        RenderExportDialog();
    }
    
    ImGui::End();
}

void ConsolePanel::AddLog(LogType type, const std::string& message, const std::string& stackTrace) {
    std::lock_guard<std::mutex> lock(logsMutex_);
    
    if (collapse_ && !logs_.empty()) {
        // Check if last log is the same
        auto& lastLog = logs_.back();
        if (lastLog.type == type && lastLog.message == message && lastLog.stackTrace == stackTrace) {
            lastLog.count++;
            return;
        }
    }
    
    logs_.emplace_back(type, message, stackTrace);
    
    // Limit log count (keep last 1000 entries)
    if (logs_.size() > 1000) {
        logs_.erase(logs_.begin(), logs_.begin() + (logs_.size() - 1000));
    }
}

void ConsolePanel::Clear() {
    std::lock_guard<std::mutex> lock(logsMutex_);
    logs_.clear();
}

void ConsolePanel::RenderLogEntry(const LogEntry& entry, int index) {
    ImGui::PushID(index);
    
    // Get color for log type
    float r, g, b;
    GetLogTypeColor(entry.type, &r, &g, &b);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(r, g, b, 1.0f));
    
    // Icon
    const char* icon = GetLogTypeIcon(entry.type);
    if (icon) {
        ImGui::Text("%s", icon);
        ImGui::SameLine();
    }
    
    // Timestamp
    ImGui::Text("[%s]", entry.timestamp.c_str());
    ImGui::SameLine();
    
    // Message
    if (entry.count > 1) {
        ImGui::Text("%s (%d)", entry.message.c_str(), entry.count);
    } else {
        ImGui::Text("%s", entry.message.c_str());
    }
    
    ImGui::PopStyleColor();
    
    // Show stack trace for errors (collapsible)
    if ((entry.type == LogType::Error || entry.type == LogType::Warning) && !entry.stackTrace.empty()) {
        ImGui::Indent();
        bool wasExpanded = entry.stackExpanded;
        bool isExpanded = ImGui::TreeNode("StackTrace", "Stack Trace (%zu frames)", entry.stackFrames.size());
        
        if (isExpanded != wasExpanded) {
            const_cast<LogEntry&>(entry).stackExpanded = isExpanded;
        }
        
        if (isExpanded) {
            RenderStackTrace(entry);
            ImGui::TreePop();
        }
        ImGui::Unindent();
    }
    
    ImGui::PopID();
}

void ConsolePanel::RenderStackTrace(const LogEntry& entry) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    
    if (!entry.stackFrames.empty()) {
        // Render parsed stack frames with code navigation
        for (size_t i = 0; i < entry.stackFrames.size(); ++i) {
            const std::string& frame = entry.stackFrames[i];
            
            // Parse file path and line number from stack frame
            // Common formats:
            // "at Class.Method() in C:\path\to\file.cs:line 123"
            // "Class::Method() (C:\path\to\file.cpp:123)"
            // "C:\path\to\file.cpp(123): Class::Method()"
            
            std::string filePath;
            int lineNumber = 0;
            ParseStackFrame(frame, filePath, lineNumber);
            
            // Render stack frame
            if (!filePath.empty() && lineNumber > 0) {
                // Make clickable with file path and line number
                std::string displayText = std::to_string(i + 1) + ". " + frame;
                ImGui::Text("%s", displayText.c_str());
                
                if (ImGui::IsItemHovered()) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    ImGui::SetTooltip("Click to open: %s:%d", filePath.c_str(), lineNumber);
                }
                
                if (ImGui::IsItemClicked()) {
                    // Navigate to code (open file in external editor or IDE)
                    NavigateToCode(filePath, lineNumber);
                }
            } else {
                // No file path found, render as plain text
                ImGui::Text("%zu. %s", i + 1, frame.c_str());
            }
        }
    } else {
        // Fallback: render raw stack trace
        ImGui::TextWrapped("%s", entry.stackTrace.c_str());
    }
    
    ImGui::PopStyleColor();
}

void ConsolePanel::ParseStackFrame(const std::string& frame, std::string& filePath, int& lineNumber) {
    filePath.clear();
    lineNumber = 0;
    
    // Try different stack trace formats
    // Format 1: "at Class.Method() in C:\path\to\file.cs:line 123"
    std::regex pattern1(R"((?:in|at)\s+([A-Za-z]:[^:]+):(?:line\s+)?(\d+))", std::regex_constants::icase);
    std::smatch match1;
    if (std::regex_search(frame, match1, pattern1)) {
        filePath = match1[1].str();
        lineNumber = std::stoi(match1[2].str());
        return;
    }
    
    // Format 2: "Class::Method() (C:\path\to\file.cpp:123)"
    std::regex pattern2(R"(\(([A-Za-z]:[^:]+):(\d+)\))");
    std::smatch match2;
    if (std::regex_search(frame, match2, pattern2)) {
        filePath = match2[1].str();
        lineNumber = std::stoi(match2[2].str());
        return;
    }
    
    // Format 3: "C:\path\to\file.cpp(123): Class::Method()"
    std::regex pattern3(R"(([A-Za-z]:[^\(]+)\((\d+)\))");
    std::smatch match3;
    if (std::regex_search(frame, match3, pattern3)) {
        filePath = match3[1].str();
        lineNumber = std::stoi(match3[2].str());
        return;
    }
    
    // Format 4: Unix-style "/path/to/file.cpp:123"
    std::regex pattern4(R"((/[^:]+):(\d+))");
    std::smatch match4;
    if (std::regex_search(frame, match4, pattern4)) {
        filePath = match4[1].str();
        lineNumber = std::stoi(match4[2].str());
        return;
    }
}

void ConsolePanel::NavigateToCode(const std::string& filePath, int lineNumber) {
    // Navigate to code file
    // On Windows, try to open with default editor or Visual Studio
    // On Linux/Mac, try to open with default editor
    
    #ifdef _WIN32
        // Use Windows shell command to open file
        std::string command = "code \"" + filePath + "\":" + std::to_string(lineNumber);
        // Alternative: "start \"\" \"" + filePath + "\""
        system(command.c_str());
    #else
        // Use xdg-open (Linux) or open (Mac)
        std::string command = "code \"" + filePath + "\":" + std::to_string(lineNumber);
        system(command.c_str());
    #endif
    
    Core::Log::InfoFmt("Navigating to: %s:%d", filePath.c_str(), lineNumber);
}

void ConsolePanel::ParseTimeString(const char* timeStr, std::chrono::system_clock::time_point& timePoint) {
    // Parse time string in format "HH:MM:SS"
    int hour = 0, minute = 0, second = 0;
    if (sscanf_s(timeStr, "%d:%d:%d", &hour, &minute, &second) == 3) {
        // Get current date
        auto now = std::chrono::system_clock::now();
        auto nowTimeT = std::chrono::system_clock::to_time_t(now);
        std::tm tm = *std::localtime(&nowTimeT);
        
        // Set time components
        tm.tm_hour = hour;
        tm.tm_min = minute;
        tm.tm_sec = second;
        
        // Convert back to time_point
        timePoint = std::chrono::system_clock::from_time_t(std::mktime(&tm));
    }
}

bool ConsolePanel::MatchesFilter(const LogEntry& entry) const {
    // Type filter
    if (entry.type == LogType::Info && !showInfo_) return false;
    if (entry.type == LogType::Warning && !showWarning_) return false;
    if (entry.type == LogType::Error && !showError_) return false;
    
    // Time filter
    if (useTimeFilter_ && !MatchesTimeFilter(entry)) {
        return false;
    }
    
    // Search filter
    if (strlen(searchFilter_) > 0) {
        std::string searchText = entry.message + " " + entry.stackTrace;
        
        if (useRegex_) {
            // Implement regex matching
            try {
                std::regex pattern(searchFilter_, std::regex_constants::icase | std::regex_constants::ECMAScript);
                if (std::regex_search(searchText, pattern)) {
                    // Match found
                } else {
                    return false;
                }
            } catch (const std::regex_error& e) {
                // Invalid regex pattern, fall back to simple search
                std::string searchLower = searchText;
                std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(), ::tolower);
                std::string filterLower = searchFilter_;
                std::transform(filterLower.begin(), filterLower.end(), filterLower.begin(), ::tolower);
                
                if (searchLower.find(filterLower) == std::string::npos) {
                    return false;
                }
            }
        } else {
            std::string searchLower = searchText;
            std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(), ::tolower);
            std::string filterLower = searchFilter_;
            std::transform(filterLower.begin(), filterLower.end(), filterLower.begin(), ::tolower);
            
            if (searchLower.find(filterLower) == std::string::npos) {
                return false;
            }
        }
    }
    
    return true;
}

bool ConsolePanel::MatchesTimeFilter(const LogEntry& entry) const {
    if (!useTimeFilter_) {
        return true;
    }
    
    // Check if entry time is within filter range
    auto entryTime = entry.timePoint;
    
    // Get current date for time comparison
    auto now = std::chrono::system_clock::now();
    auto nowTimeT = std::chrono::system_clock::to_time_t(now);
    auto entryTimeT = std::chrono::system_clock::to_time_t(entryTime);
    
    // Convert to tm for time comparison
    std::tm nowTm = *std::localtime(&nowTimeT);
    std::tm entryTm = *std::localtime(&entryTimeT);
    
    // Compare times (hours, minutes, seconds)
    int entrySeconds = entryTm.tm_hour * 3600 + entryTm.tm_min * 60 + entryTm.tm_sec;
    int startSeconds = 0; // Default to start of day
    int endSeconds = 23 * 3600 + 59 * 60 + 59; // Default to end of day
    
    // Parse filter times if set
    if (filterStartTime_.time_since_epoch().count() > 0) {
        auto startTimeT = std::chrono::system_clock::to_time_t(filterStartTime_);
        std::tm startTm = *std::localtime(&startTimeT);
        startSeconds = startTm.tm_hour * 3600 + startTm.tm_min * 60 + startTm.tm_sec;
    }
    
    if (filterEndTime_.time_since_epoch().count() > 0) {
        auto endTimeT = std::chrono::system_clock::to_time_t(filterEndTime_);
        std::tm endTm = *std::localtime(&endTimeT);
        endSeconds = endTm.tm_hour * 3600 + endTm.tm_min * 60 + endTm.tm_sec;
    }
    
    // Check if entry time is within range
    if (startSeconds <= endSeconds) {
        // Normal range (e.g., 10:00 to 15:00)
        return entrySeconds >= startSeconds && entrySeconds <= endSeconds;
    } else {
        // Wrapped range (e.g., 22:00 to 02:00, spans midnight)
        return entrySeconds >= startSeconds || entrySeconds <= endSeconds;
    }
}

const char* ConsolePanel::GetLogTypeIcon(LogType type) const {
    switch (type) {
        case LogType::Info:
            return "ℹ";
        case LogType::Warning:
            return "⚠";
        case LogType::Error:
            return "✖";
        default:
            return "";
    }
}

void ConsolePanel::GetLogTypeColor(LogType type, float* r, float* g, float* b) const {
    switch (type) {
        case LogType::Info:
            *r = 0.7f; *g = 0.9f; *b = 1.0f; // Light blue
            break;
        case LogType::Warning:
            *r = 1.0f; *g = 0.8f; *b = 0.2f; // Yellow
            break;
        case LogType::Error:
            *r = 1.0f; *g = 0.3f; *b = 0.3f; // Red
            break;
        default:
            *r = 1.0f; *g = 1.0f; *b = 1.0f; // White
            break;
    }
}

bool ConsolePanel::ExportLogs(const std::string& filePath, const std::string& format) const {
    std::lock_guard<std::mutex> lock(logsMutex_);
    
    // Filter logs based on current filter settings
    std::vector<LogEntry> logsToExport;
    for (const auto& entry : logs_) {
        if (MatchesFilter(entry)) {
            logsToExport.push_back(entry);
        }
    }
    
    if (format == "csv") {
        return ExportToCSV(filePath, logsToExport);
    } else if (format == "html") {
        return ExportToHTML(filePath, logsToExport);
    } else {
        return ExportToTXT(filePath, logsToExport);
    }
}

bool ConsolePanel::ExportLogsFiltered(const std::string& filePath, const std::string& format,
                                      LogType filterType, 
                                      const std::chrono::system_clock::time_point& startTime,
                                      const std::chrono::system_clock::time_point& endTime) const {
    std::lock_guard<std::mutex> lock(logsMutex_);
    
    std::vector<LogEntry> logsToExport;
    for (const auto& entry : logs_) {
        // Type filter
        if (filterType != LogType::Info && entry.type != filterType) {
            continue;
        }
        
        // Time filter
        bool inTimeRange = true;
        if (startTime.time_since_epoch().count() > 0) {
            inTimeRange = entry.timePoint >= startTime;
        }
        if (endTime.time_since_epoch().count() > 0) {
            inTimeRange = inTimeRange && entry.timePoint <= endTime;
        }
        
        if (inTimeRange) {
            logsToExport.push_back(entry);
        }
    }
    
    if (format == "csv") {
        return ExportToCSV(filePath, logsToExport);
    } else if (format == "html") {
        return ExportToHTML(filePath, logsToExport);
    } else {
        return ExportToTXT(filePath, logsToExport);
    }
}

void ConsolePanel::GetLogStatistics(int& infoCount, int& warningCount, int& errorCount) const {
    std::lock_guard<std::mutex> lock(logsMutex_);
    
    infoCount = 0;
    warningCount = 0;
    errorCount = 0;
    
    for (const auto& entry : logs_) {
        switch (entry.type) {
            case LogType::Info:
                infoCount += entry.count;
                break;
            case LogType::Warning:
                warningCount += entry.count;
                break;
            case LogType::Error:
                errorCount += entry.count;
                break;
        }
    }
}

void ConsolePanel::RenderExportDialog() {
    if (!showExportDialog_) {
        return;
    }
    
    ImGui::OpenPopup("Export Logs");
    
    if (ImGui::BeginPopupModal("Export Logs", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Export Format:");
        const char* formats[] = { "TXT", "CSV", "HTML" };
        ImGui::Combo("##Format", &exportFormat_, formats, IM_ARRAYSIZE(formats));
        
        ImGui::Separator();
        
        ImGui::Text("Export Path:");
        ImGui::InputText("##Path", exportPath_, sizeof(exportPath_));
        
        ImGui::Checkbox("Export Filtered Logs Only", &exportFiltered_);
        
        ImGui::Separator();
        
        if (ImGui::Button("Export", ImVec2(120, 0))) {
            std::string format = formats[exportFormat_];
            std::transform(format.begin(), format.end(), format.begin(), ::tolower);
            
            bool success = false;
            if (exportFiltered_) {
                success = ExportLogs(std::string(exportPath_), format);
            } else {
                std::lock_guard<std::mutex> lock(logsMutex_);
                success = ExportLogs(std::string(exportPath_), format);
            }
            
            if (success) {
                Core::Log::InfoFmt("Exported logs to: %s", exportPath_);
                showExportDialog_ = false;
                memset(exportPath_, 0, sizeof(exportPath_));
            } else {
                Core::Log::ErrorFmt("Failed to export logs to: %s", exportPath_);
            }
            
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            showExportDialog_ = false;
            memset(exportPath_, 0, sizeof(exportPath_));
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
}

bool ConsolePanel::ExportToTXT(const std::string& filePath, const std::vector<LogEntry>& logsToExport) const {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    
    file << "=== Engine Log Export ===\n";
    file << "Total Logs: " << logsToExport.size() << "\n";
    file << "Export Time: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\n\n";
    
    for (const auto& entry : logsToExport) {
        // Type
        const char* typeStr = "";
        switch (entry.type) {
            case LogType::Info: typeStr = "INFO"; break;
            case LogType::Warning: typeStr = "WARNING"; break;
            case LogType::Error: typeStr = "ERROR"; break;
        }
        
        file << "[" << entry.timestamp << "] [" << typeStr << "] ";
        if (entry.count > 1) {
            file << entry.message << " (x" << entry.count << ")\n";
        } else {
            file << entry.message << "\n";
        }
        
        // Stack trace
        if (!entry.stackTrace.empty()) {
            file << "Stack Trace:\n";
            if (!entry.stackFrames.empty()) {
                for (size_t i = 0; i < entry.stackFrames.size(); ++i) {
                    file << "  " << (i + 1) << ". " << entry.stackFrames[i] << "\n";
                }
            } else {
                file << entry.stackTrace << "\n";
            }
        }
        
        file << "\n";
    }
    
    file.close();
    return true;
}

bool ConsolePanel::ExportToCSV(const std::string& filePath, const std::vector<LogEntry>& logsToExport) const {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    
    // CSV header
    file << "Timestamp,Type,Message,Count,StackTrace\n";
    
    for (const auto& entry : logsToExport) {
        // Type
        const char* typeStr = "";
        switch (entry.type) {
            case LogType::Info: typeStr = "INFO"; break;
            case LogType::Warning: typeStr = "WARNING"; break;
            case LogType::Error: typeStr = "ERROR"; break;
        }
        
        // Escape CSV special characters
        auto escapeCSV = [](const std::string& str) -> std::string {
            if (str.find(',') != std::string::npos || str.find('"') != std::string::npos || str.find('\n') != std::string::npos) {
                std::string escaped = "\"";
                for (char c : str) {
                    if (c == '"') escaped += "\"\"";
                    else escaped += c;
                }
                escaped += "\"";
                return escaped;
            }
            return str;
        };
        
        file << entry.timestamp << ",";
        file << typeStr << ",";
        file << escapeCSV(entry.message) << ",";
        file << entry.count << ",";
        file << escapeCSV(entry.stackTrace) << "\n";
    }
    
    file.close();
    return true;
}

bool ConsolePanel::ExportToHTML(const std::string& filePath, const std::vector<LogEntry>& logsToExport) const {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    
    file << "<!DOCTYPE html>\n";
    file << "<html><head><title>Engine Log Export</title>\n";
    file << "<style>\n";
    file << "body { font-family: monospace; background: #1e1e1e; color: #d4d4d4; padding: 20px; }\n";
    file << ".log-entry { margin: 5px 0; padding: 5px; border-left: 3px solid; }\n";
    file << ".info { border-color: #4ec9b0; }\n";
    file << ".warning { border-color: #dcdcaa; }\n";
    file << ".error { border-color: #f48771; }\n";
    file << ".timestamp { color: #808080; }\n";
    file << ".stacktrace { margin-left: 20px; color: #808080; font-size: 0.9em; }\n";
    file << "</style>\n";
    file << "</head><body>\n";
    file << "<h1>Engine Log Export</h1>\n";
    file << "<p>Total Logs: " << logsToExport.size() << "</p>\n";
    file << "<hr>\n";
    
    for (const auto& entry : logsToExport) {
        const char* typeClass = "";
        const char* typeStr = "";
        switch (entry.type) {
            case LogType::Info: typeClass = "info"; typeStr = "INFO"; break;
            case LogType::Warning: typeClass = "warning"; typeStr = "WARNING"; break;
            case LogType::Error: typeClass = "error"; typeStr = "ERROR"; break;
        }
        
        file << "<div class=\"log-entry " << typeClass << "\">\n";
        file << "<span class=\"timestamp\">[" << entry.timestamp << "]</span> ";
        file << "<strong>[" << typeStr << "]</strong> ";
        
        // Escape HTML
        std::string escapedMessage = entry.message;
        size_t pos = 0;
        while ((pos = escapedMessage.find('<', pos)) != std::string::npos) {
            escapedMessage.replace(pos, 1, "&lt;");
            pos += 4;
        }
        pos = 0;
        while ((pos = escapedMessage.find('>', pos)) != std::string::npos) {
            escapedMessage.replace(pos, 1, "&gt;");
            pos += 4;
        }
        
        file << escapedMessage;
        if (entry.count > 1) {
            file << " <em>(x" << entry.count << ")</em>";
        }
        file << "\n";
        
        // Stack trace
        if (!entry.stackTrace.empty()) {
            file << "<div class=\"stacktrace\">\n";
            file << "<strong>Stack Trace:</strong><br>\n";
            if (!entry.stackFrames.empty()) {
                for (size_t i = 0; i < entry.stackFrames.size(); ++i) {
                    std::string frame = entry.stackFrames[i];
                    pos = 0;
                    while ((pos = frame.find('<', pos)) != std::string::npos) {
                        frame.replace(pos, 1, "&lt;");
                        pos += 4;
                    }
                    pos = 0;
                    while ((pos = frame.find('>', pos)) != std::string::npos) {
                        frame.replace(pos, 1, "&gt;");
                        pos += 4;
                    }
                    file << (i + 1) << ". " << frame << "<br>\n";
                }
            } else {
                std::string stack = entry.stackTrace;
                pos = 0;
                while ((pos = stack.find('\n', pos)) != std::string::npos) {
                    stack.replace(pos, 1, "<br>");
                    pos += 4;
                }
                file << stack << "\n";
            }
            file << "</div>\n";
        }
        
        file << "</div>\n";
    }
    
    file << "</body></html>\n";
    file.close();
    return true;
}

void LogEntry::ParseStackTrace(const std::string& stack) {
    stackFrames.clear();
    
    if (stack.empty()) {
        return;
    }
    
    // Parse stack trace lines (split by newline)
    std::istringstream iss(stack);
    std::string line;
    while (std::getline(iss, line)) {
        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);
        
        if (!line.empty()) {
            stackFrames.push_back(line);
        }
    }
}

} // namespace UI
} // namespace Engine
