#pragma once

#include <string>

class ExceptionHandler {
public:
    static void init(const std::string& log_filename = "stacktrace.log");
    static void log_stacktrace(const std::string& reason);
    static std::string get_log_filename();

private:
    static std::string log_filename_;
};
