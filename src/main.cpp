#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <future>
#include <functional>
#include <locale>
#include <codecvt>
#include <csignal>
#include <csetjmp>
#include "exception_handler.h"

static std::string get_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

#define LOG_INFO(msg) \
    std::cout << "[" << get_timestamp() << "] [INFO] " << msg << std::endl

#define LOG_ERROR(msg) \
    std::cerr << "[" << get_timestamp() << "] [ERROR] " << msg << std::endl

// ============================================================================
// Test Functions
// ============================================================================

void level3_function() {
    LOG_INFO("level3_function: about to throw runtime_error");
    throw std::runtime_error("deep exception in level3");
}

void level2_function() {
    LOG_INFO("level2_function: calling level3");
    level3_function();
}

void level1_function() {
    LOG_INFO("level1_function: calling level2");
    level2_function();
}

// Test 1: Deep call stack with exception
void test_deep_call_stack() {
    LOG_INFO("test_deep_call_stack: starting");
    level1_function();
}

// Test 2: Nested exceptions (std::throw_with_nested)
void test_nested_exceptions() {
    LOG_INFO("test_nested_exceptions: starting");
    try {
        try {
            LOG_INFO("test_nested_exceptions: throwing inner exception");
            throw std::runtime_error("inner exception");
        } catch (...) {
            LOG_INFO("test_nested_exceptions: catching and re-throwing with nesting");
            std::throw_with_nested(std::runtime_error("outer exception"));
        }
    } catch (...) {
        LOG_INFO("test_nested_exceptions: catching nested exception");
        ExceptionHandler::log_stacktrace("nested exception (std::throw_with_nested)");
    }
}

// Test 3: Exception in child thread
void test_thread_exception() {
    LOG_INFO("test_thread_exception: starting, will spawn thread");
    std::thread t([]() {
        LOG_INFO("test_thread_exception: thread started, about to throw");
        throw std::runtime_error("exception in child thread");
    });
    LOG_INFO("test_thread_exception: joining thread");
    t.join();
    LOG_INFO("test_thread_exception: thread joined");
}

// Test 4: Custom exception type
void test_custom_exception() {
    struct CustomException : public std::exception {
        const char* what() const noexcept override {
            return "custom exception: something went wrong";
        }
    };
    LOG_INFO("test_custom_exception: throwing custom exception");
    throw CustomException();
}

// Test 5: Invalid memory access (SIGSEGV)
void test_invalid_memory() {
    LOG_INFO("test_invalid_memory: about to dereference nullptr");
    int* ptr = nullptr;
    *ptr = 42;
}

// Test 6: Division by zero (SIGFPE)
void test_division_by_zero() {
    LOG_INFO("test_division_by_zero: about to divide by zero");
    int x = 1;
    int y = 0;
    volatile int z = x / y;
    (void)z;
}

// Test 7: std::logic_error
void test_logic_error() {
    LOG_INFO("test_logic_error: throwing logic_error");
    throw std::logic_error("logic error: invalid argument");
}

// Test 8: std::runtime_error
void test_runtime_error() {
    LOG_INFO("test_runtime_error: throwing runtime_error");
    throw std::runtime_error("runtime error: system failure");
}

// Test 9: std::out_of_range
void test_out_of_range() {
    LOG_INFO("test_out_of_range: accessing out-of-bounds vector element");
    std::vector<int> v;
    v.at(100) = 1;
}

// Test 10: std::invalid_argument
void test_invalid_argument() {
    LOG_INFO("test_invalid_argument: throwing invalid_argument");
    throw std::invalid_argument("invalid argument: must be positive");
}

// Test 11: std::length_error
void test_length_error() {
    LOG_INFO("test_length_error: throwing length_error");
    throw std::length_error("length error: exceeds maximum size");
}

// Test 12: std::overflow_error
void test_overflow_error() {
    LOG_INFO("test_overflow_error: throwing overflow_error");
    throw std::overflow_error("overflow error: value too large");
}

// Test 13: std::underflow_error
void test_underflow_error() {
    LOG_INFO("test_underflow_error: throwing underflow_error");
    throw std::underflow_error("underflow error: value too small");
}

// Test 14: Re-throw exception
void test_rethrow_exception() {
    LOG_INFO("test_rethrow_exception: catching and re-throwing");
    try {
        try {
            LOG_INFO("test_rethrow_exception: throwing initial exception");
            throw std::runtime_error("initial exception");
        } catch (...) {
            LOG_INFO("test_rethrow_exception: catching and re-throwing");
            throw;
        }
    } catch (...) {
        LOG_INFO("test_rethrow_exception: catching re-thrown exception");
        ExceptionHandler::log_stacktrace("re-thrown exception");
    }
}

// Test 15: Multiple exceptions in sequence
void test_multiple_exceptions() {
    LOG_INFO("test_multiple_exceptions: throwing first exception");
    try {
        throw std::runtime_error("first exception");
    } catch (...) {
        ExceptionHandler::log_stacktrace("multiple exceptions - first");
    }

    LOG_INFO("test_multiple_exceptions: throwing second exception");
    try {
        throw std::logic_error("second exception");
    } catch (...) {
        ExceptionHandler::log_stacktrace("multiple exceptions - second");
    }
}

// Test 16: Exception with inner exception
void test_exception_with_inner() {
    LOG_INFO("test_exception_with_inner: starting");
    try {
        throw std::runtime_error("outer error");
    } catch (...) {
        try {
            throw std::logic_error("inner error");
        } catch (...) {
            ExceptionHandler::log_stacktrace("exception with inner exception");
        }
    }
}

// Test 17: Async/future exception
void test_future_exception() {
    LOG_INFO("test_future_exception: starting");
    std::future<void> f = std::async(std::launch::async, []() {
        LOG_INFO("test_future_exception: async task throwing");
        throw std::runtime_error("async exception");
    });
    try {
        f.get();
    } catch (...) {
        LOG_INFO("test_future_exception: caught future exception");
        ExceptionHandler::log_stacktrace("async/future exception");
    }
}

// Test 18: Void pointer dereference
void test_void_pointer_dereference() {
    LOG_INFO("test_void_pointer_dereference: about to dereference void pointer");
    void* p = nullptr;
    *(int*)p = 100;
}

// Test 19: Stack overflow (may not trigger on all platforms)
void recursive_function(int depth) {
    if (depth > 0) {
        recursive_function(depth + 1);
    }
}

void test_stack_overflow() {
    LOG_INFO("test_stack_overflow: causing stack overflow");
    recursive_function(1);
}

// Test 20: Abort signal (SIGABRT)
void test_abort() {
    LOG_INFO("test_abort: calling abort()");
    std::abort();
}

// Test 21: SIGILL (Illegal instruction)
void test_illegal_instruction() {
    LOG_INFO("test_illegal_instruction: triggering illegal instruction");
#if defined(__x86_64__) || defined(_M_X64)
    __asm__ volatile(".byte 0xFF, 0xFF, 0xFF, 0xFF");
#elif defined(__aarch64__)
    __asm__ volatile(".long 0xFFFFFFFF");
#else
    raise(SIGILL);
#endif
}

// Test 22: SIGTRAP (Trace/breakpoint trap)
void test_sigtrap() {
    LOG_INFO("test_sigtrap: raising SIGTRAP");
    raise(SIGTRAP);
}

// Test 23: std::bad_alloc
void test_bad_alloc() {
    LOG_INFO("test_bad_alloc: about to allocate huge memory");
    std::vector<int> v;
    v.resize(SIZE_MAX);
}

// Test 24: std::bad_cast
void test_bad_cast() {
    LOG_INFO("test_bad_cast: triggering bad_cast");
    struct Base { virtual ~Base() {} };
    struct Derived : Base {};
    Base* b = new Derived();
    try {
        Derived* d = dynamic_cast<Derived*>(b);
        (void)d;
    } catch (...) {
        // 通常 bad_cast 不抛出而是返回 nullptr
    }
    delete b;

    // 强制触发 bad_cast
    struct A { virtual ~A() {} };
    struct B { virtual ~B() {} };
    struct C : A, B {};
    A* a = new C();
    B* b_ptr = dynamic_cast<B*>(a);
    (void)b_ptr;
}

// Test 25: std::bad_typeid
void test_bad_typeid() {
    LOG_INFO("test_bad_typeid: triggering bad_typeid");
    struct Polymorphic { virtual ~Polymorphic() {} };
    Polymorphic* p = nullptr;
    try {
        typeid(*p);
    } catch (...) {
        ExceptionHandler::log_stacktrace("bad_typeid caught in catch");
    }
}

// Test 26: std::bad_exception
void test_bad_exception() {
    LOG_INFO("test_bad_exception: throwing bad_exception");
    throw std::bad_exception();
}

// Test 27: null function pointer call
void test_null_function_pointer() {
    LOG_INFO("test_null_function_pointer: calling null function pointer");
    typedef void (*FuncPtr)();
    FuncPtr fp = nullptr;
    fp();
}

// Test 28: assertion failure (SIGABRT variant)
void test_assertion_failure() {
    LOG_INFO("test_assertion_failure: triggering assertion-like condition");
    bool condition = false;
    if (!condition) {
        LOG_ERROR("Assertion failed: condition must be true");
        std::terminate();
    }
}

// Test 29: exception in constructor
struct ThrowingInConstructor {
    ThrowingInConstructor() {
        LOG_INFO("ThrowingInConstructor: constructor throwing");
        throw std::runtime_error("exception in constructor");
    }
};

void test_exception_in_constructor() {
    LOG_INFO("test_exception_in_constructor: creating object that throws in ctor");
    try {
        ThrowingInConstructor obj;
    } catch (...) {
        LOG_INFO("test_exception_in_constructor: caught exception from constructor");
        ExceptionHandler::log_stacktrace("exception in constructor");
    }
}

// Test 30: exception in destructor (during stack unwinding)
struct ThrowingInDestructor {
    ~ThrowingInDestructor() {
        LOG_INFO("ThrowingInDestructor: destructor throwing");
        throw std::runtime_error("exception in destructor");
    }
};

void test_exception_in_destructor() {
    LOG_INFO("test_exception_in_destructor: creating object that throws in dtor");
    try {
        ThrowingInDestructor obj;
    } catch (...) {
        LOG_INFO("test_exception_in_destructor: caught exception from destructor");
        ExceptionHandler::log_stacktrace("exception in destructor");
    }
}

// Test 31: SIGPIPE (broken pipe)
void test_sigpipe() {
    LOG_INFO("test_sigpipe: triggering SIGPIPE");
    raise(SIGPIPE);
}

// Test 32: SIGSYS (bad system call)
void test_sigsys() {
    LOG_INFO("test_sigsys: triggering SIGSYS");
    raise(SIGSYS);
}

// ============================================================================
// Test Runner
// ============================================================================

void run_test(const std::string& name, int test_case) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "[" << get_timestamp() << "] Running Test " << test_case
              << ": " << name << std::endl;
    std::cout << "========================================" << std::endl;

    try {
        switch (test_case) {
            case 1:  test_deep_call_stack(); break;
            case 2:  test_nested_exceptions(); break;
            case 3:  test_thread_exception(); break;
            case 4:  test_custom_exception(); break;
            case 5:  test_invalid_memory(); break;
            case 6:  test_division_by_zero(); break;
            case 7:  test_logic_error(); break;
            case 8:  test_runtime_error(); break;
            case 9:  test_out_of_range(); break;
            case 10: test_invalid_argument(); break;
            case 11: test_length_error(); break;
            case 12: test_overflow_error(); break;
            case 13: test_underflow_error(); break;
            case 14: test_rethrow_exception(); break;
            case 15: test_multiple_exceptions(); break;
            case 16: test_exception_with_inner(); break;
            case 17: test_future_exception(); break;
            case 18: test_void_pointer_dereference(); break;
            case 19: test_stack_overflow(); break;
            case 20: test_abort(); break;
            case 21: test_illegal_instruction(); break;
            case 22: test_sigtrap(); break;
            case 23: test_bad_alloc(); break;
            case 24: test_bad_cast(); break;
            case 25: test_bad_typeid(); break;
            case 26: test_bad_exception(); break;
            case 27: test_null_function_pointer(); break;
            case 28: test_assertion_failure(); break;
            case 29: test_exception_in_constructor(); break;
            case 30: test_exception_in_destructor(); break;
            case 31: test_sigpipe(); break;
            case 32: test_sigsys(); break;
            default: LOG_ERROR("Unknown test case: " << test_case);
        }
    } catch (const std::exception& e) {
        std::cout << "[" << get_timestamp() << "] [CATCH] std::exception: "
                  << e.what() << std::endl;
        ExceptionHandler::log_stacktrace(std::string("std::exception: ") + e.what());
    } catch (...) {
        std::cout << "[" << get_timestamp() << "] [CATCH] unknown exception"
                  << std::endl;
        ExceptionHandler::log_stacktrace("unknown exception type");
    }
}

int main(int argc, char* argv[]) {
    ExceptionHandler::init("stacktrace.log");
    std::remove(ExceptionHandler::get_log_filename().c_str());

    std::cout << "╔════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║         Stack Trace Logging Test Suite                     ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════════════════════╝" << std::endl;
    std::cout << "Log file: " << ExceptionHandler::get_log_filename() << std::endl;
    std::cout << "Start time: " << get_timestamp() << std::endl;

    std::vector<std::pair<std::string, int>> tests = {
        {"Deep Call Stack",                        1},
        {"Nested Exceptions (throw_with_nested)",  2},
        {"Exception in Child Thread",              3},
        {"Custom Exception Type",                  4},
        {"Invalid Memory Access (SIGSEGV)",        5},
        {"Division by Zero (SIGFPE)",              6},
        {"std::logic_error",                       7},
        {"std::runtime_error",                     8},
        {"std::out_of_range",                      9},
        {"std::invalid_argument",                  10},
        {"std::length_error",                      11},
        {"std::overflow_error",                    12},
        {"std::underflow_error",                   13},
        {"Re-throw Exception",                     14},
        {"Multiple Exceptions in Sequence",         15},
        {"Exception with Inner Exception",          16},
        {"Async/Future Exception",                  17},
        {"Void Pointer Dereference",                18},
        {"Stack Overflow",                          19},
        {"Abort Signal (SIGABRT)",                  20},
        {"Illegal Instruction (SIGILL)",            21},
        {"Trace Trap (SIGTRAP)",                    22},
        {"std::bad_alloc",                          23},
        {"std::bad_cast",                           24},
        {"std::bad_typeid",                         25},
        {"std::bad_exception",                      26},
        {"Null Function Pointer Call",              27},
        {"Assertion Failure",                        28},
        {"Exception in Constructor",                29},
        {"Exception in Destructor",                 30},
        {"Broken Pipe (SIGPIPE)",                   31},
        {"Bad System Call (SIGSYS)",                32},
    };

    std::vector<int> safe_tests = {1, 2, 4, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 23, 24, 25, 26, 28, 29, 30};
    std::vector<int> crash_tests = {3, 5, 6, 18, 19, 20, 21, 22, 27, 31, 32};

    if (argc > 1) {
        int test_case = std::stoi(argv[1]);
        if (test_case >= 1 && test_case <= (int)tests.size()) {
            run_test(tests[test_case - 1].first, test_case);
        } else {
            LOG_ERROR("Invalid test case. Use 1-" << tests.size());
        }
    } else {
        std::cout << "\nUsage: " << argv[0] << " <test_case>" << std::endl;
        std::cout << "\nAvailable tests (" << tests.size() << " total):" << std::endl;
        for (size_t i = 0; i < tests.size(); ++i) {
            std::cout << "  " << std::setw(2) << (i + 1) << ": " << tests[i].first << std::endl;
        }

        std::cout << "\n Safe tests (no crash):";
        for (int t : safe_tests) std::cout << " " << t;
        std::cout << "\n Crash tests (process terminates):";
        for (int t : crash_tests) std::cout << " " << t;
        std::cout << "\n" << std::endl;

        std::cout << "Running safe tests..." << std::endl;
        for (int t : safe_tests) {
            run_test(tests[t - 1].first, t);
        }

        std::cout << "\n" << get_timestamp()
                  << " All safe tests completed." << std::endl;
        std::cout << "To test crash scenarios, run individually:" << std::endl;
        std::cout << "  ./hello 5   # SIGSEGV" << std::endl;
        std::cout << "  ./hello 20  # SIGABRT" << std::endl;
    }

    std::cout << "\n========================================" << std::endl;
    std::cout << "End time: " << get_timestamp() << std::endl;
    std::cout << "Check stacktrace.log for stack traces" << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}
