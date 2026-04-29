#include "Stacktrace/Stacktrace.h"

#include <sstream>
#include <iomanip>

#ifdef STACKTRACE_HAS_BOOST
#include <boost/stacktrace.hpp>
#endif

namespace StacktraceNS {

Stacktrace::Stacktrace(size_t maxFrames) {
    frames_.reserve(maxFrames);
    CaptureImpl();
}

Stacktrace::~Stacktrace() = default;

std::string Stacktrace::ToString() const {
#ifdef STACKTRACE_HAS_BOOST
    std::ostringstream oss;
    oss << boost::stacktrace::stacktrace();
    return oss.str();
#else
    return ToStringSimple();
#endif
}

std::string Stacktrace::ToStringSimple() const {
    std::ostringstream oss;
    oss << "Stacktrace (" << frames_.size() << " frames):\n";

    for (size_t i = 0; i < frames_.size(); ++i) {
        const auto& frame = frames_[i];
        oss << std::setw(2) << i << "# ";

        if (!frame.symbol.empty()) {
            oss << Demangle(frame.symbol.c_str());
        } else if (frame.address) {
            oss << "0x" << std::hex << reinterpret_cast<uintptr_t>(frame.address);
        } else {
            oss << "(unknown)";
        }

        if (!frame.filename.empty()) {
            oss << " in " << frame.filename;
            if (frame.lineNumber > 0) {
                oss << ":" << std::dec << frame.lineNumber;
            }
        }

        oss << "\n";
    }
    return oss.str();
}

std::string Stacktrace::Capture(size_t maxFrames) {
    Stacktrace st(maxFrames);
    return st.ToString();
}

void Stacktrace::CaptureImpl() {
#ifdef STACKTRACE_HAS_BOOST
    // When using Boost, the actual capture happens in ToString()
#else
    // Non-boost implementations define their own CaptureImpl
#endif
}

std::string Demangle(const char* name) {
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

} // namespace StacktraceNS
