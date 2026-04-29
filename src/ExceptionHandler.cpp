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

static std::string BuildLogContent(const std::string& reason, int signalNum,
                                    const std::string& stacktrace) {
    std::ostringstream oss;
    oss << "╔════════════════════════════════════════════════════════════════════════╗" << std::endl;
    oss << "║ STACK TRACE LOG ENTRY                                                    ║" << std::endl;
    oss << "╠════════════════════════════════════════════════════════════════════════╣" << std::endl;
    oss << "║ Timestamp: " << GetTimestamp() << std::endl;
    oss << "║ Thread ID:  " << GetThreadId() << std::endl;
    oss << "║ Reason:     " << reason << std::endl;
    if (signalNum > 0) {
        oss << "║ Signal:     " << GetSignalName(signalNum) << " (" << signalNum << ")" << std::endl;
    }
    oss << "╠════════════════════════════════════════════════════════════════════════╣" << std::endl;
    oss << "║ Stack Trace:                                                             ║" << std::endl;
    oss << "╚════════════════════════════════════════════════════════════════════════╝" << std::endl;
    oss << stacktrace << std::endl;
    oss << "╔════════════════════════════════════════════════════════════════════════╗" << std::endl;
    oss << "║ END OF STACK TRACE                                                      ║" << std::endl;
    oss << "╚════════════════════════════════════════════════════════════════════════╝" << std::endl;
    oss << std::endl;
    return oss.str();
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
        std::string msg = "[" + GetTimestamp() + "] [WARN] LogStacktrace re-entrant call detected, ignoring";
        if (logCallback_) {
            logCallback_(LogLevel::WARN, msg);
        } else {
            std::cerr << msg << std::endl;
        }
        return;
    }

    std::lock_guard<std::mutex> lock(logMutex);

    std::string stacktrace = StacktraceNS::Stacktrace::Capture();
    std::string content = BuildLogContent(reason, signalNum, stacktrace);

    std::ofstream ofs(logFilename_, std::ios::app);
    if (ofs) {
        ofs << content;

        // If LogCallback is set, forward the full stacktrace content through it
        if (logCallback_) {
            logCallback_(LogLevel::FATAL, content);
        } else {
            std::cerr << "[" << GetTimestamp() << "] [INFO] Stack trace logged to "
                      << logFilename_ << std::endl;
        }
    } else {
        std::string msg = "Failed to open log file: " + logFilename_;
        if (logCallback_) {
            logCallback_(LogLevel::ERROR, msg + "\n" + content);
        } else {
            std::cerr << "[" << GetTimestamp() << "] [ERROR] " << msg << std::endl;
            std::cerr << content << std::endl;
        }
    }

    loggingInProgress = false;
}

std::string ExceptionHandler::GetLogFilename() {
    return logFilename_;
}

void ExceptionHandler::SetLogCallback(LogCallback callback) {
    logCallback_ = std::move(callback);
}

ExceptionHandler::LogCallback ExceptionHandler::GetLogCallback() {
    return logCallback_;
}
