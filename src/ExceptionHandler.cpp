#include "ExceptionHandler.h"

#include <Stacktrace/Stacktrace.h>
#include <fstream>
#include <iostream>
#include <mutex>
#include <csignal>
#include <atomic>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <thread>

namespace {
    std::mutex logMutex;
    std::atomic<bool> loggingInProgress(false);
}

std::string ExceptionHandler::logFilename_;
ExceptionHandler::LogHook ExceptionHandler::logHook_;
ExceptionHandler::LogCallback ExceptionHandler::logCallback_;

std::string GetTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    std::stringstream ss;
    ss << std::put_time(std::localtime(&timeT), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

std::string GetThreadId() {
    std::stringstream ss;
    ss << std::this_thread::get_id();
    return ss.str();
}

std::string GetSignalName(int sig) {
    switch (sig) {
        case SIGSEGV: return "SIGSEGV (Invalid memory access)";
        case SIGABRT: return "SIGABRT (Abort)";
        case SIGFPE:  return "SIGFPE (Floating point exception)";
        case SIGBUS:  return "SIGBUS (Bus error)";
        case SIGILL:  return "SIGILL (Illegal instruction)";
        case SIGTRAP: return "SIGTRAP (Trace/breakpoint trap)";
        case SIGPIPE: return "SIGPIPE (Broken pipe)";
        case SIGSYS:  return "SIGSYS (Bad system call)";
        default:       return "Unknown signal (" + std::to_string(sig) + ")";
    }
}

void WriteLogHeader(std::ofstream& ofs, const std::string& reason, int signalNum = 0) {
    ofs << "╔════════════════════════════════════════════════════════════════════════╗" << std::endl;
    ofs << "║ STACK TRACE LOG ENTRY                                                    ║" << std::endl;
    ofs << "╠════════════════════════════════════════════════════════════════════════╣" << std::endl;
    ofs << "║ Timestamp: " << GetTimestamp() << std::endl;
    ofs << "║ Thread ID:  " << GetThreadId() << std::endl;
    ofs << "║ Reason:     " << reason << std::endl;
    if (signalNum > 0) {
        ofs << "║ Signal:     " << GetSignalName(signalNum) << " (" << signalNum << ")" << std::endl;
    }
    ofs << "╠════════════════════════════════════════════════════════════════════════╣" << std::endl;
    ofs << "║ Stack Trace:                                                             ║" << std::endl;
    ofs << "╚════════════════════════════════════════════════════════════════════════╝" << std::endl;

    ofs << StacktraceNS::Stacktrace::Capture() << std::endl;

    ofs << "╔════════════════════════════════════════════════════════════════════════╗" << std::endl;
    ofs << "║ END OF STACK TRACE                                                      ║" << std::endl;
    ofs << "╚════════════════════════════════════════════════════════════════════════╝" << std::endl;
    ofs << std::endl;
}

void ExceptionHandler::Init(const std::string& logFilename) {
    logFilename_ = logFilename;

    std::set_terminate([]() {
        LogStacktrace("std::terminate called (uncaught exception)");
        std::_Exit(1);
    });

    std::signal(SIGSEGV, [](int sig) {
        LogStacktrace("SIGSEGV", sig);
        std::_Exit(1);
    });
    std::signal(SIGABRT, [](int sig) {
        LogStacktrace("SIGABRT", sig);
        std::_Exit(1);
    });
    std::signal(SIGFPE, [](int sig) {
        LogStacktrace("SIGFPE", sig);
        std::_Exit(1);
    });
    std::signal(SIGBUS, [](int sig) {
        LogStacktrace("SIGBUS", sig);
        std::_Exit(1);
    });
    std::signal(SIGILL, [](int sig) {
        LogStacktrace("SIGILL", sig);
        std::_Exit(1);
    });
    std::signal(SIGTRAP, [](int sig) {
        LogStacktrace("SIGTRAP", sig);
        std::_Exit(1);
    });
    std::signal(SIGPIPE, [](int sig) {
        LogStacktrace("SIGPIPE", sig);
        std::_Exit(1);
    });
    std::signal(SIGSYS, [](int sig) {
        LogStacktrace("SIGSYS", sig);
        std::_Exit(1);
    });
}

void ExceptionHandler::LogStacktrace(const std::string& reason, int signalNum) {
    if (loggingInProgress.exchange(true)) {
        std::cerr << "[" << GetTimestamp() << "] [WARN] LogStacktrace re-entrant call detected, ignoring" << std::endl;
        return;
    }

    std::lock_guard<std::mutex> lock(logMutex);

    std::ofstream ofs(logFilename_, std::ios::app);
    if (ofs) {
        WriteLogHeader(ofs, reason, signalNum);
        std::string msg = "Stack trace logged to " + logFilename_;
        if (logCallback_) {
            logCallback_(LogLevel::INFO, msg);
        } else {
            std::cerr << "[" << GetTimestamp() << "] [INFO] " << msg << std::endl;
        }

        // Call log hook if set (for custom log forwarding, e.g., to syslog)
        if (logHook_) {
            std::ifstream ifs(logFilename_, std::ios::ate);
            if (ifs) {
                std::string content((std::istreambuf_iterator<char>(ifs)),
                                     std::istreambuf_iterator<char>());
                logHook_(logFilename_, content);
            }
        }
    } else {
        std::string msg = "Failed to open log file: " + logFilename_;
        if (logCallback_) {
            logCallback_(LogLevel::ERROR, msg);
        } else {
            std::cerr << "[" << GetTimestamp() << "] [ERROR] " << msg << std::endl;
        }
    }

    loggingInProgress = false;
}

std::string ExceptionHandler::GetLogFilename() {
    return logFilename_;
}

void ExceptionHandler::SetLogHook(LogHook hook) {
    logHook_ = std::move(hook);
}

ExceptionHandler::LogHook ExceptionHandler::GetLogHook() {
    return logHook_;
}

void ExceptionHandler::SetLogCallback(LogCallback callback) {
    logCallback_ = std::move(callback);
}

ExceptionHandler::LogCallback ExceptionHandler::GetLogCallback() {
    return logCallback_;
}
