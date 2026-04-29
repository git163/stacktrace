#pragma once

#include <string>

class ExceptionHandler {
public:
    static void Init(const std::string& logFilename = "stacktrace.log");
    static void LogStacktrace(const std::string& reason, int signalNum = 0);
    static std::string GetLogFilename();

private:
    static std::string logFilename_;
};
