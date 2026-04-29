#include "exception_handler.h"

#include <boost/stacktrace.hpp>
#include <fstream>
#include <iostream>
#include <mutex>
#include <csignal>
#include <atomic>

namespace {
    std::mutex log_mutex_;
    std::atomic<bool> logging_in_progress_(false);
}

std::string ExceptionHandler::log_filename_;

void ExceptionHandler::init(const std::string& log_filename) {
    log_filename_ = log_filename;

    std::set_terminate([]() {
        log_stacktrace("std::terminate called (uncaught exception)");
        std::_Exit(1);
    });

    std::signal(SIGSEGV, [](int) {
        log_stacktrace("SIGSEGV");
        std::_Exit(1);
    });
    std::signal(SIGABRT, [](int) {
        log_stacktrace("SIGABRT");
        std::_Exit(1);
    });
    std::signal(SIGFPE, [](int) {
        log_stacktrace("SIGFPE");
        std::_Exit(1);
    });
    std::signal(SIGBUS, [](int) {
        log_stacktrace("SIGBUS");
        std::_Exit(1);
    });
}

void ExceptionHandler::log_stacktrace(const std::string& reason) {
    if (logging_in_progress_.exchange(true)) return;

    std::lock_guard<std::mutex> lock(log_mutex_);

    std::ofstream ofs(log_filename_, std::ios::app);
    if (ofs) {
        ofs << "=== " << reason << " ===" << std::endl;
        ofs << boost::stacktrace::stacktrace() << std::endl;
        ofs << std::endl;
    }

    logging_in_progress_ = false;
}

std::string ExceptionHandler::get_log_filename() {
    return log_filename_;
}
