#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "exception_handler.h"

void level3_function() {
    throw std::runtime_error("deep exception");
}

void level2_function() {
    level3_function();
}

void level1_function() {
    level2_function();
}

void test_nested_exceptions() {
    try {
        try {
            throw std::runtime_error("inner exception");
        } catch (...) {
            std::throw_with_nested(std::runtime_error("outer exception"));
        }
    } catch (...) {
        ExceptionHandler::log_stacktrace("nested exception");
    }
}

void test_thread_exception() {
    std::thread t([]() {
        throw std::runtime_error("exception in child thread");
    });
    t.join();
}

void test_custom_exception() {
    struct CustomException : public std::exception {
        const char* what() const noexcept override {
            return "custom exception message";
        }
    };
    throw CustomException();
}

void test_invalid_memory() {
    int* ptr = nullptr;
    *ptr = 42;
}

void test_division_by_zero() {
    int x = 1;
    int y = 0;
    volatile int z = x / y;
    (void)z;
}

void test_logic_error() {
    throw std::logic_error("logic error exception");
}

void test_runtime_error() {
    throw std::runtime_error("runtime error exception");
}

void test_out_of_range() {
    std::vector<int> v;
    v.at(100) = 1;
}

void run_test(const std::string& name, int test_case) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "Running Test " << test_case << ": " << name << std::endl;
    std::cout << "========================================" << std::endl;

    try {
        switch (test_case) {
            case 1:
                level1_function();
                break;
            case 2:
                test_nested_exceptions();
                break;
            case 3:
                test_thread_exception();
                break;
            case 4:
                test_custom_exception();
                break;
            case 5:
                test_invalid_memory();
                break;
            case 6:
                test_division_by_zero();
                break;
            case 7:
                test_logic_error();
                break;
            case 8:
                test_runtime_error();
                break;
            case 9:
                test_out_of_range();
                break;
            default:
                std::cout << "Unknown test case" << std::endl;
        }
    } catch (...) {
        std::cout << "Exception caught and logged" << std::endl;
        ExceptionHandler::log_stacktrace("caught exception");
    }
}

int main(int argc, char* argv[]) {
    ExceptionHandler::init("stacktrace.log");
    std::remove(ExceptionHandler::get_log_filename().c_str());

    std::cout << "=== Stack Trace Logging Test Suite ===" << std::endl;
    std::cout << "Log file: " << ExceptionHandler::get_log_filename() << std::endl;

    std::vector<std::pair<std::string, int>> tests = {
        {"Nested Exception Call Chain", 1},
        {"Nested Exceptions (std::throw_with_nested)", 2},
        {"Exception in Child Thread", 3},
        {"Custom Exception Type", 4},
        {"Invalid Memory Access (SIGSEGV)", 5},
        {"Division by Zero (SIGFPE)", 6},
        {"Logic Error", 7},
        {"Runtime Error", 8},
        {"Out of Range", 9}
    };

    if (argc > 1) {
        int test_case = std::stoi(argv[1]);
        if (test_case >= 1 && test_case <= (int)tests.size()) {
            run_test(tests[test_case - 1].first, test_case);
        } else {
            std::cout << "Invalid test case. Use 1-" << tests.size() << std::endl;
        }
    } else {
        std::cout << "\nUsage: ./hello <test_case>" << std::endl;
        std::cout << "Available tests:" << std::endl;
        for (size_t i = 0; i < tests.size(); ++i) {
            std::cout << "  " << (i + 1) << ": " << tests[i].first << std::endl;
        }
        std::cout << "\nRunning safe tests (1, 2, 4, 7, 8, 9)..." << std::endl;
        std::cout << "Note: Tests 3, 5, 6 crash the process for signal handling demo" << std::endl;

        std::vector<int> safe_tests = {1, 2, 4, 7, 8, 9};
        for (int t : safe_tests) {
            run_test(tests[t - 1].first, t);
        }
    }

    std::cout << "\n========================================" << std::endl;
    std::cout << "All tests completed. Check stacktrace.log" << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}
