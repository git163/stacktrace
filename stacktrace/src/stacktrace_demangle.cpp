#include "stacktrace/stacktrace.h"

#include <cxxabi.h>
#include <memory>
#include <cstdlib>

namespace stacktrace {

// Shared demangle implementation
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
