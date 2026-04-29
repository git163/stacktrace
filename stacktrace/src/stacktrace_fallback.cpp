#if !defined(STACKTRACE_HAS_BOOST) && !defined(STACKTRACE_PLATFORM_LINUX) && !defined(STACKTRACE_PLATFORM_MAC)

#include "stacktrace/stacktrace.h"

#include <cxxabi.h>
#include <memory>
#include <cstdlib>

namespace stacktrace {

// Fallback implementation - only outputs addresses
// Use addr2line to resolve: addr2line -e <executable> <address>

void Stacktrace::capture_impl() {
    // No way to capture stack trace without platform-specific APIs
    // Leave frames_ empty
}

std::string demangle(const char* name) {
    if (!name) return "";

    int status = 0;
    std::unique_ptr<char, decltype(&std::free)> demangled(
        abi::__cxa_demangle(name, nullptr, nullptr, &status),
        std::free
    );

    if (status == 0 && demangled) {
        return demangled.get();
    }
    return name;
}

} // namespace stacktrace

#endif
