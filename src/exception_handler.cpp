#include "exception_handler.h"

#include <boost/stacktrace.hpp>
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
    std::mutex log_mutex_;
    std::atomic<bool> logging_in_progress_(false);
}

std::string ExceptionHandler::log_filename_;

std::string get_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

std::string get_thread_id() {
    std::stringstream ss;
    ss << std::this_thread::get_id();
    return ss.str();
}

std::string get_signal_name(int sig) {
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

void write_log_header(std::ofstream& ofs, const std::string& reason, int signal_num = 0) {
    ofs << "╔════════════════════════════════════════════════════════════════════════╗" << std::endl;
    ofs << "║ STACK TRACE LOG ENTRY                                                    ║" << std::endl;
    ofs << "╠════════════════════════════════════════════════════════════════════════╣" << std::endl;
    ofs << "║ Timestamp: " << get_timestamp() << std::endl;
    ofs << "║ Thread ID:  " << get_thread_id() << std::endl;
    ofs << "║ Reason:     " << reason << std::endl;
    if (signal_num > 0) {
        ofs << "║ Signal:     " << get_signal_name(signal_num) << " (" << signal_num << ")" << std::endl;
    }
    ofs << "╠════════════════════════════════════════════════════════════════════════╣" << std::endl;
    ofs << "║ Stack Trace:                                                             ║" << std::endl;
    ofs << "╚════════════════════════════════════════════════════════════════════════╝" << std::endl;

    boost::stacktrace::stacktrace st = boost::stacktrace::stacktrace();
    ofs << st << std::endl;

    ofs << "╔════════════════════════════════════════════════════════════════════════╗" << std::endl;
    ofs << "║ END OF STACK TRACE                                                      ║" << std::endl;
    ofs << "╚════════════════════════════════════════════════════════════════════════╝" << std::endl;
    ofs << std::endl;
}

void ExceptionHandler::init(const std::string& log_filename) {
    log_filename_ = log_filename;

    std::set_terminate([]() {
        log_stacktrace("std::terminate called (uncaught exception)");
        std::_Exit(1);
    });

    std::signal(SIGSEGV, [](int sig) {
        log_stacktrace("SIGSEGV", sig);
        std::_Exit(1);
    });
    std::signal(SIGABRT, [](int sig) {
        log_stacktrace("SIGABRT", sig);
        std::_Exit(1);
    });
    std::signal(SIGFPE, [](int sig) {
        log_stacktrace("SIGFPE", sig);
        std::_Exit(1);
    });
    std::signal(SIGBUS, [](int sig) {
        log_stacktrace("SIGBUS", sig);
        std::_Exit(1);
    });
    std::signal(SIGILL, [](int sig) {
        log_stacktrace("SIGILL", sig);
        std::_Exit(1);
    });
    std::signal(SIGTRAP, [](int sig) {
        log_stacktrace("SIGTRAP", sig);
        std::_Exit(1);
    });
    std::signal(SIGPIPE, [](int sig) {
        log_stacktrace("SIGPIPE", sig);
        std::_Exit(1);
    });
    std::signal(SIGSYS, [](int sig) {
        log_stacktrace("SIGSYS", sig);
        std::_Exit(1);
    });
}

void ExceptionHandler::log_stacktrace(const std::string& reason, int signal_num) {
    if (logging_in_progress_.exchange(true)) {
        std::cerr << "[" << get_timestamp() << "] [WARN] log_stacktrace re-entrant call detected, ignoring" << std::endl;
        return;
    }

    std::lock_guard<std::mutex> lock(log_mutex_);

    std::ofstream ofs(log_filename_, std::ios::app);
    if (ofs) {
        write_log_header(ofs, reason, signal_num);
        std::cerr << "[" << get_timestamp() << "] [INFO] Stack trace logged to "
                  << log_filename_ << std::endl;
    } else {
        std::cerr << "[" << get_timestamp() << "] [ERROR] Failed to open log file: "
                  << log_filename_ << std::endl;
    }

    logging_in_progress_ = false;
}

std::string ExceptionHandler::get_log_filename() {
    return log_filename_;
}
