#pragma once

#include <string>
#include <functional>

class ExceptionHandler {
public:
    using LogHook = std::function<void(const std::string& logPath, const std::string& content)>;

    static void Init(const std::string& logFilename = "stacktrace.log");
    static void LogStacktrace(const std::string& reason, int signalNum = 0);
    static std::string GetLogFilename();

    static void SetLogHook(LogHook hook);
    static LogHook GetLogHook();

private:
    static std::string logFilename_;
    static LogHook logHook_;
};
